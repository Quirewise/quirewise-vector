#include <stdio.h>
#include <string.h>

#include "quirewise/core/core.h"
#include "quirewise/vector/vector.h"

#include "vector_reader.h"

static const char *const qw_vector_formats[] = {"svg", "svgz", "dxf", "dwg"};

static const QwExtension qw_vector_extensions[] = {
    {".svg", "svg"}, {".svgz", "svgz"}, {".dxf", "dxf"}, {".dwg", "dwg"}};

static const uint8_t qw_magic_svg[] = {'<', 's', 'v', 'g'};
static const uint8_t qw_magic_dwg[] = {'A', 'C', '1', '0'};

static const QwMagic qw_vector_magic[] = {
    {qw_magic_svg, sizeof(qw_magic_svg), 0, "svg", 95},
    {qw_magic_dwg, sizeof(qw_magic_dwg), 0, "dwg", 95}};

static const char *qw_vector_basename(const char *path) {
    const char *slash;
    const char *backslash;
    const char *base;
    if (path == NULL) {
        return "vector";
    }
    slash = strrchr(path, '/');
    backslash = strrchr(path, '\\');
    base = path;
    if (slash != NULL && slash + 1 > base) {
        base = slash + 1;
    }
    if (backslash != NULL && backslash + 1 > base) {
        base = backslash + 1;
    }
    return base[0] != '\0' ? base : "vector";
}

static int qw_vector_status_to_core(int reader_status, QwReport *report,
                                    const char *code) {
    QwStatus status;
    switch (reader_status) {
    case QWVECTOR_READER_INVALID_ARGUMENT:
        status = QW_STATUS_ERR_INVALID_ARGUMENT;
        break;
    case QWVECTOR_READER_OUT_OF_MEMORY:
        status = QW_STATUS_ERR_OUT_OF_MEMORY;
        break;
    case QWVECTOR_READER_FORMAT:
        status = QW_STATUS_ERR_FORMAT;
        break;
    case QWVECTOR_READER_UNSUPPORTED:
        status = QW_STATUS_ERR_UNSUPPORTED;
        break;
    case QWVECTOR_READER_RESOURCE_LIMIT:
        status = QW_STATUS_ERR_RESOURCE_LIMIT;
        break;
    default:
        status = QW_STATUS_ERR_INTERNAL;
        break;
    }
    if (report != NULL) {
        qw_report_add_error(report, status, code,
                            "the vector reader rejected the input");
    }
    return status;
}

static int qw_vector_read(const QwProvider *provider, QwSource *source,
                          const QwReadOptions *options,
                          QwDocumentBuilder *builder, QwReport *report) {
    QwBuffer raw;
    QwLimits limits;
    QwError error;
    QwVectorReaderImage image;
    QwArena *arena;
    QwMetadata *metadata;
    QwFixedPage *page;
    QwFixedBlock *block;
    uint8_t *copy;
    size_t zero = 0u;
    const char *format;
    const char *path;
    int status;

    (void)provider;
    if (options != NULL && options->has_page_range) {
        if (report != NULL) {
            qw_report_add_error(report, QW_STATUS_ERR_UNSUPPORTED,
                                "vector/page_range_unsupported",
                                "a vector file has one rendered page; a page range does not apply");
        }
        return QW_STATUS_ERR_UNSUPPORTED;
    }
    format = options != NULL && options->format_hint != NULL
                 ? options->format_hint
                 : "svg";
    path = options != NULL ? options->source_path : NULL;
    qw_limits_init(&limits);
    if (options != NULL) {
        limits = options->limits;
    }
    qw_limits_apply_defaults(&limits);
    qw_buffer_init(&raw);
    qw_error_clear(&error);
    status = qw_source_read_all(source, &raw, &limits, &error);
    if (status != QW_STATUS_OK) {
        if (report != NULL) {
            qw_report_set_error(report, &error);
        }
        qw_buffer_free(&raw);
        return status;
    }
    memset(&image, 0, sizeof(image));
    status = qwvector_reader_render(raw.data, raw.size, format, &image);
    if (status != QWVECTOR_READER_OK) {
        qw_buffer_free(&raw);
        return qw_vector_status_to_core(status, report,
                                        "vector/render_failed");
    }
    status = qw_document_builder_set_source(builder, format, raw.size, path);
    if (status == QW_STATUS_OK) {
        status = qw_document_builder_enable_view(builder, QW_VIEW_FIXED);
    }
    if (status != QW_STATUS_OK) {
        qwvector_reader_image_free(&image);
        qw_buffer_free(&raw);
        return status;
    }
    arena = qw_document_builder_arena(builder);
    metadata = qw_document_builder_metadata(builder);
    if (metadata != NULL) {
        metadata->title = qw_arena_strdup(arena, qw_vector_basename(path));
        metadata->page_count = 1u;
        metadata->has_page_count = 1;
    }
    page = qw_builder_add_fixed_page(builder, (double)image.width,
                                     (double)image.height, 0);
    block = page != NULL ? qw_fixed_page_add_block(page, QW_FIXED_IMAGE) : NULL;
    copy = (uint8_t *)qw_arena_alloc(arena, image.size, 1);
    if (page == NULL || block == NULL || copy == NULL) {
        qwvector_reader_image_free(&image);
        qw_buffer_free(&raw);
        return QW_STATUS_ERR_OUT_OF_MEMORY;
    }
    memcpy(copy, image.data, image.size);
    block->bbox.x0 = 0.0;
    block->bbox.y0 = 0.0;
    block->bbox.x1 = (double)image.width;
    block->bbox.y1 = (double)image.height;
    block->confidence = 0.95;
    block->has_confidence = 1;
    block->image.data = copy;
    block->image.size = image.size;
    block->image.pixel_width = image.width;
    block->image.pixel_height = image.height;
    block->image.media_type = qw_arena_strdup(arena, "image/png");
    block->image.name = qw_arena_strdup(arena, "render.png");
    if (block->image.media_type == NULL || block->image.name == NULL) {
        qwvector_reader_image_free(&image);
        qw_buffer_free(&raw);
        return QW_STATUS_ERR_OUT_OF_MEMORY;
    }
    (void)qw_fixed_page_set_reading_order(page, &zero, 1u, 0.95, 1);
    if (report != NULL) {
        QwMetrics *metrics = qw_report_metrics(report);
        metrics->bytes_read = raw.size;
        metrics->pages = 1u;
        metrics->blocks = 1u;
    }
    qwvector_reader_image_free(&image);
    qw_buffer_free(&raw);
    return QW_STATUS_OK;
}

static const QwProvider qw_vector_provider_descriptor = {
    "vector",
    "1",
    qw_vector_formats,
    sizeof(qw_vector_formats) / sizeof(qw_vector_formats[0]),
    qw_vector_extensions,
    sizeof(qw_vector_extensions) / sizeof(qw_vector_extensions[0]),
    {QW_VIEW_MASK(QW_VIEW_FIXED), QW_TIER_T2, QW_QUALITY_B, 0, qw_vector_read},
    {NULL, 0, QW_VIEW_MASK(QW_VIEW_FIXED), QW_VIEW_MASK(QW_VIEW_FIXED), 0,
     QW_TIER_T3, QW_QUALITY_C, NULL},
    {0, 0, 0, 0, 0, 0, 0},
    {"corpus/quirewise-vector/vector@1.0", NULL, 0, "reports/quirewise-vector/vector.json"},
    qw_vector_magic,
    sizeof(qw_vector_magic) / sizeof(qw_vector_magic[0])};

const QwProvider *quirewise_vector_provider(void) {
    return &qw_vector_provider_descriptor;
}

QwStatus quirewise_vector_register(QwError *error) {
    return qw_registry_register(&qw_vector_provider_descriptor, error);
}




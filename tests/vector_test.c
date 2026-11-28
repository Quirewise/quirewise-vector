#include <stdio.h>
#include <string.h>

#include "quirewise/core/core.h"
#include "quirewise/vector/vector.h"

#ifndef QW_VECTOR_SVG_FIXTURE
#  define QW_VECTOR_SVG_FIXTURE "sample.svg"
#endif
#ifndef QW_VECTOR_SVGZ_FIXTURE
#  define QW_VECTOR_SVGZ_FIXTURE "sample.svgz"
#endif
#ifndef QW_VECTOR_DXF_FIXTURE
#  define QW_VECTOR_DXF_FIXTURE "sample.dxf"
#endif

static int fail(const char *message) {
    fprintf(stderr, "vector_test: %s\n", message);
    return 1;
}

static int read_vector(const char *path, const char *format,
                       QwDocument **out_document, QwReport *report) {
    QwReadOptions options;
    QwSource source;
    QwError error;
    int status;
    qw_read_options_init(&options);
    options.format_hint = format;
    options.source_path = path;
    status = qw_source_file(path, &source, &error);
    if (status != QW_STATUS_OK) {
        return status;
    }
    status = qw_read(&source, &options, out_document, report);
    qw_source_close(&source);
    return status;
}

static int check_png_page(QwDocument *document) {
    const QwFixedView *fixed = qw_document_fixed(document);
    if (fixed == NULL || fixed->page_count != 1u ||
        fixed->pages[0].block_count == 0u ||
        fixed->pages[0].blocks[0].kind != QW_FIXED_IMAGE ||
        fixed->pages[0].blocks[0].image.data == NULL ||
        fixed->pages[0].blocks[0].image.size < 8u ||
        memcmp(fixed->pages[0].blocks[0].image.data + 1, "PNG", 3) != 0) {
        return 0;
    }
    return 1;
}

int main(void) {
    QwError error;
    QwReport *report = NULL;
    QwDocument *document = NULL;
    int status;

    qw_error_clear(&error);
    status = quirewise_vector_register(&error);
    if (status != QW_STATUS_OK) {
        return fail("registration failed");
    }
    report = qw_report_create();
    if (report == NULL) {
        return fail("report allocation failed");
    }
    status = read_vector(QW_VECTOR_SVG_FIXTURE, "svg", &document, report);
    if (status != QW_STATUS_OK || document == NULL ||
        !check_png_page(document)) {
        qw_document_free(document);
        qw_report_destroy(report);
        return fail("SVG did not become a PNG Fixed page");
    }
    qw_document_free(document);
    document = NULL;

    status = read_vector(QW_VECTOR_SVGZ_FIXTURE, "svgz", &document, report);
    if (status != QW_STATUS_OK || document == NULL ||
        !check_png_page(document)) {
        qw_document_free(document);
        qw_report_destroy(report);
        return fail("SVGZ did not become a PNG Fixed page");
    }
    qw_document_free(document);
    document = NULL;

    status = read_vector(QW_VECTOR_DXF_FIXTURE, "dxf", &document, report);
    if (status != QW_STATUS_OK || document == NULL ||
        !check_png_page(document)) {
        qw_document_free(document);
        qw_report_destroy(report);
        return fail("DXF did not become a PNG Fixed page");
    }
    qw_document_free(document);
    qw_report_destroy(report);
    puts("vector_test: ok");
    return 0;
}

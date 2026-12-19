/*
 * The only translation unit that includes the restored v0.3 vector headers.
 */

#include <stdlib.h>
#include <string.h>

#include "quirewise/vector/internal/cad.h"
#include "quirewise/image/pixels.h"
#include "quirewise/vector/internal/svg.h"
#include "quirewise/vector/internal/svgz.h"

#include "vector_reader.h"

static int qwvector_reader_norm(int status) {
    switch (status) {
    case 0:
        return QWVECTOR_READER_OK;
    case 1:
    case -1:
        return QWVECTOR_READER_INVALID_ARGUMENT;
    case 2:
    case -2:
        return QWVECTOR_READER_OUT_OF_MEMORY;
    case 3:
    case -3:
        return QWVECTOR_READER_FORMAT;
    case 4:
    case -4:
        return QWVECTOR_READER_UNSUPPORTED;
    case 5:
    case -5:
        return QWVECTOR_READER_RESOURCE_LIMIT;
    default:
        return QWVECTOR_READER_FORMAT;
    }
}

static int qwvector_reader_rgba_to_png(const uint8_t *pixels, size_t stride,
                                       uint32_t width, uint32_t height,
                                       QwVectorReaderImage *out_image) {
    QwImagePixels image;
    uint8_t *rgb;
    size_t row;
    size_t column;
    int status;

    if (pixels == NULL || width == 0u || height == 0u) {
        return QWVECTOR_READER_FORMAT;
    }
    rgb = (uint8_t *)malloc((size_t)width * height * 3u);
    if (rgb == NULL) {
        return QWVECTOR_READER_OUT_OF_MEMORY;
    }
    for (row = 0; row < height; row++) {
        const uint8_t *source = pixels + row * stride;
        uint8_t *target = rgb + row * (size_t)width * 3u;
        for (column = 0; column < width; column++) {
            unsigned alpha = source[column * 4u + 3u];
            unsigned red = source[column * 4u + 0u];
            unsigned green = source[column * 4u + 1u];
            unsigned blue = source[column * 4u + 2u];
            target[column * 3u + 0u] =
                (uint8_t)((red * alpha + 255u * (255u - alpha)) / 255u);
            target[column * 3u + 1u] =
                (uint8_t)((green * alpha + 255u * (255u - alpha)) / 255u);
            target[column * 3u + 2u] =
                (uint8_t)((blue * alpha + 255u * (255u - alpha)) / 255u);
        }
    }
    memset(&image, 0, sizeof(image));
    image.pixels = rgb;
    image.size = (size_t)width * height * 3u;
    image.stride = (size_t)width * 3u;
    image.width = width;
    image.height = height;
    image.format = QWIMAGE_PIXEL_RGB24;
    status = (int)qwimage_pixels_encode(&image, QWIMAGE_ENCODE_PNG,
                                        &out_image->data, &out_image->size);
    free(rgb);
    if (status != QW_STATUS_OK) {
        return qwvector_reader_norm(status);
    }
    out_image->width = width;
    out_image->height = height;
    return QWVECTOR_READER_OK;
}

static int qwvector_reader_svg(const void *data, size_t size,
                               QwVectorReaderImage *out_image) {
    QwSvgImage image;
    int status;
    memset(&image, 0, sizeof(image));
    status = (int)qwvector_svg_decode(data, size, &image, NULL);
    if (status != QW_SVG_OK) {
        qwvector_svg_image_free(&image);
        return qwvector_reader_norm(status);
    }
    status = qwvector_reader_rgba_to_png(image.pixels, image.stride,
                                         image.width, image.height, out_image);
    qwvector_svg_image_free(&image);
    return status;
}

static int qwvector_reader_svgz(const void *data, size_t size,
                                QwVectorReaderImage *out_image) {
    QwSvgzDocument document;
    int status;
    memset(&document, 0, sizeof(document));
    status = (int)qwvector_svgz_decode(data, size, &document);
    if (status != QW_SVGZ_OK) {
        qwvector_svgz_document_free(&document);
        return qwvector_reader_norm(status);
    }
    status = qwvector_reader_svg(document.svg_utf8, document.svg_size,
                                 out_image);
    qwvector_svgz_document_free(&document);
    return status;
}

static int qwvector_reader_cad(const void *data, size_t size,
                               QwVectorReaderImage *out_image) {
    QwCadDocument *document = NULL;
    QwCadImage image;
    int status;
    memset(&image, 0, sizeof(image));
    status = (int)qwvector_cad_parse(data, size, &document);
    if (status != QW_CAD_OK) {
        qwvector_cad_document_free(document);
        return qwvector_reader_norm(status);
    }
    status = (int)qwvector_cad_render_rgba(document, 1600u, &image);
    if (status != QW_CAD_OK) {
        qwvector_cad_image_free(&image);
        qwvector_cad_document_free(document);
        return qwvector_reader_norm(status);
    }
    status = qwvector_reader_rgba_to_png(image.pixels, image.stride,
                                         image.width, image.height, out_image);
    qwvector_cad_image_free(&image);
    qwvector_cad_document_free(document);
    return status;
}

int qwvector_reader_render(const void *data, size_t size, const char *format,
                           QwVectorReaderImage *out_image) {
    if (data == NULL || size == 0u || format == NULL || out_image == NULL) {
        return QWVECTOR_READER_INVALID_ARGUMENT;
    }
    memset(out_image, 0, sizeof(*out_image));
    if (strcmp(format, "svg") == 0) {
        return qwvector_reader_svg(data, size, out_image);
    }
    if (strcmp(format, "svgz") == 0) {
        return qwvector_reader_svgz(data, size, out_image);
    }
    if (strcmp(format, "dxf") == 0 || strcmp(format, "dwg") == 0) {
        return qwvector_reader_cad(data, size, out_image);
    }
    return QWVECTOR_READER_UNSUPPORTED;
}

void qwvector_reader_image_free(QwVectorReaderImage *image) {
    if (image == NULL) {
        return;
    }
    qwimage_pixels_buffer_release(image->data);
    memset(image, 0, sizeof(*image));
}

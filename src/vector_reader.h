#ifndef QUIREWISE_VECTOR_READER_H
#define QUIREWISE_VECTOR_READER_H

#include <stddef.h>
#include <stdint.h>

#define QWVECTOR_READER_OK 0
#define QWVECTOR_READER_INVALID_ARGUMENT (-1)
#define QWVECTOR_READER_OUT_OF_MEMORY (-2)
#define QWVECTOR_READER_FORMAT (-3)
#define QWVECTOR_READER_UNSUPPORTED (-4)
#define QWVECTOR_READER_RESOURCE_LIMIT (-5)

typedef struct QwVectorReaderImage {
    uint8_t *data;   /* malloc-owned PNG bytes */
    size_t size;
    uint32_t width;
    uint32_t height;
} QwVectorReaderImage;

int qwvector_reader_render(const void *data, size_t size, const char *format,
                           QwVectorReaderImage *out_image);
void qwvector_reader_image_free(QwVectorReaderImage *image);

#ifdef __cplusplus
}
#endif

#endif /* QUIREWISE_VECTOR_READER_H */



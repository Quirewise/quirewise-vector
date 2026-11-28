#ifndef QUIREWISE_VECTOR_CAD_H
#define QUIREWISE_VECTOR_CAD_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define QUIREWISE_VECTOR_CAD_ABI_VERSION 1u

typedef enum QwCadStatus {
    QW_CAD_OK = 0,
    QW_CAD_ERR_INVALID_ARGUMENT = -1,
    QW_CAD_ERR_OUT_OF_MEMORY = -2,
    QW_CAD_ERR_FORMAT = -3,
    QW_CAD_ERR_UNSUPPORTED = -4,
    QW_CAD_ERR_RESOURCE_LIMIT = -5
} QwCadStatus;

typedef enum QwCadFormat {
    QW_CAD_FORMAT_UNKNOWN = 0,
    QW_CAD_FORMAT_DXF_ASCII,
    QW_CAD_FORMAT_DXF_BINARY,
    QW_CAD_FORMAT_DWG
} QwCadFormat;

typedef struct QwCadPoint {
    double x;
    double y;
} QwCadPoint;

typedef struct QwCadBounds {
    double min_x;
    double min_y;
    double max_x;
    double max_y;
} QwCadBounds;

/* RGBA8, top-down, owned by the caller; release with qw_cad_image_free(). */
typedef struct QwCadImage {
    uint8_t *pixels;
    size_t size;
    size_t stride;
    uint32_t width;
    uint32_t height;
} QwCadImage;

/* One text entity. Strings are borrowed until qw_cad_document_free(). */
typedef struct QwCadTextInfo {
    const char *text;
    size_t text_size;
    double x;
    double y;
    double height;
    double rotation;
    const char *layer;
    size_t layer_size;
} QwCadTextInfo;

typedef struct QwCadDocument QwCadDocument;

/*! Return the ABI version compiled into the installed vector package. */
uint32_t qwvector_cad_abi_version(void);

/* Returns 1 when the bytes look like DXF (ASCII or binary) or DWG. */
int qwvector_cad_probe(const void *data, size_t size);

/* Parses DXF (ASCII or binary) and DWG R13/R14/R2000/R2004/R2007/R2010/
 * R2013/R2018 (AC1012/AC1014/AC1015/AC1018/AC1021/AC1024/AC1027/AC1032)
 * with LINE/CIRCLE/ARC/LWPOLYLINE and TEXT entities in this release. */
QwCadStatus qwvector_cad_parse(const void *data, size_t size,
                         QwCadDocument **out_document);
/*! Return the detected CAD format of a parsed document. */
QwCadFormat qwvector_cad_format(const QwCadDocument *document);
/*! Return the number of supported geometric entities. */
size_t qwvector_cad_entity_count(const QwCadDocument *document);
/*! Return the number of distinct layers. */
size_t qwvector_cad_layer_count(const QwCadDocument *document);
/*! Return the model-space bounding box of all entities. */
QwCadStatus qwvector_cad_bounds(const QwCadDocument *document, QwCadBounds *out_bounds);

/*! Return the number of text entities. */
size_t qwvector_cad_text_count(const QwCadDocument *document);
/*! Return one text entity by index; strings are borrowed from the document. */
QwCadStatus qwvector_cad_text_at(const QwCadDocument *document, size_t index,
                           QwCadTextInfo *out_text);

/* Rasterise the model at the requested pixel width. Height follows the model
 * aspect ratio. Text is drawn with a placeholder bar because the vector
 * package has no glyph engine yet; use qwvector_cad_render_svg() when real text is
 * required. */
QwCadStatus qwvector_cad_render_rgba(const QwCadDocument *document, uint32_t width,
                               QwCadImage *out_image);

/* Emit SVG with one group per layer, vector strokes and real <text> elements. */
QwCadStatus qwvector_cad_render_svg(const QwCadDocument *document, char **out_svg,
                              size_t *out_size);

/*! Release a document returned by qw_cad_parse(); NULL is accepted. */
void qwvector_cad_document_free(QwCadDocument *document);
/*! Release pixels returned by qw_cad_render_rgba(); NULL is accepted. */
void qwvector_cad_image_free(QwCadImage *image);
/*! Release a buffer returned by qw_cad_render_svg(); NULL is accepted. */
void qwvector_cad_buffer_free(void *buffer);
/*! Return a static human-readable name for a status code. */
const char *qwvector_cad_status_string(QwCadStatus status);

#ifdef __cplusplus
}
#endif

#endif

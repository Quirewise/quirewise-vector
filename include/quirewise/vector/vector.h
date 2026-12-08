#ifndef QUIREWISE_VECTOR_VECTOR_H
#define QUIREWISE_VECTOR_VECTOR_H

/*
 * Quirewise::Vector - vector/CAD readers for the v0.4 contract.
 *
 * SVG/SVGZ and DXF/DWG are rendered to a raster page and stored as a Fixed
 * page with embedded PNG bytes. Read-only T2/B.
 */

#include "quirewise/core/core.h"

#ifdef __cplusplus
extern "C" {
#endif

QW_API const QwProvider *quirewise_vector_provider(void);
QW_API QwStatus quirewise_vector_register(QwError *error);

#ifdef __cplusplus
}
#endif

#endif /* QUIREWISE_VECTOR_VECTOR_H */

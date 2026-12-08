#ifndef QUIREWISE_VECTOR_SVGZ_PARSER_INTERNAL_H
#define QUIREWISE_VECTOR_SVGZ_PARSER_INTERNAL_H

#include "quirewise/types/format.h"

int qwvector_svgz_decompress_internal(const void *data, size_t size,
                                uint8_t **out_svg, size_t *out_svg_size,
                                QwConvertReport *report);

#endif

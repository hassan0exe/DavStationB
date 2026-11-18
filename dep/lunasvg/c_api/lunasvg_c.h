// SPDX-FileCopyrightText: 2026 djparentx
// SPDX-License-Identifier: MIT

// Small C interface over the lunasvg 2.4.1 C++ API.
// Only covers what imgui_freetype.cpp uses to render SVG font glyphs.

#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct lunasvg_document lunasvg_document;
typedef struct lunasvg_matrix lunasvg_matrix;
typedef struct lunasvg_bitmap lunasvg_bitmap;
typedef struct lunasvg_box lunasvg_box;

/* Document. Returns NULL if the data is not a valid SVG. */
lunasvg_document* lunasvg_document_load_from_data(const void* data, size_t size);
void lunasvg_document_destroy(lunasvg_document* document);
void lunasvg_document_get_box(const lunasvg_document* document, lunasvg_box* box);
void lunasvg_document_set_matrix(lunasvg_document* document, const lunasvg_matrix* matrix);
void lunasvg_document_set_identity_matrix(lunasvg_document* document);
void lunasvg_document_render(const lunasvg_document* document, lunasvg_bitmap* bitmap, const lunasvg_matrix* matrix);

/* Matrix. Created as identity. The modifiers apply in place, same as lunasvg::Matrix. */
lunasvg_matrix* lunasvg_matrix_create(void);
void lunasvg_matrix_destroy(lunasvg_matrix* matrix);
void lunasvg_matrix_identity(lunasvg_matrix* matrix);
void lunasvg_matrix_scale(lunasvg_matrix* matrix, double sx, double sy);
void lunasvg_matrix_translate(lunasvg_matrix* matrix, double tx, double ty);
void lunasvg_matrix_transform(lunasvg_matrix* matrix, double a, double b, double c, double d, double e, double f);

/* Bitmap over caller-owned pixels (premultiplied ARGB32, BGRA in memory on little endian). */
lunasvg_bitmap* lunasvg_bitmap_create_with_data(uint8_t* data, uint32_t width, uint32_t height, uint32_t stride);
void lunasvg_bitmap_destroy(lunasvg_bitmap* bitmap);

/* Box */
lunasvg_box* lunasvg_box_create(void);
void lunasvg_box_destroy(lunasvg_box* box);
void lunasvg_box_get_values(const lunasvg_box* box, double* x, double* y, double* w, double* h);

#ifdef __cplusplus
}
#endif

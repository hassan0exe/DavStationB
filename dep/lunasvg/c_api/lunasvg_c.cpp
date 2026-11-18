// SPDX-FileCopyrightText: 2026 djparentx
// SPDX-License-Identifier: MIT

#include "lunasvg_c.h"

#include "lunasvg.h"

#include <memory>

struct lunasvg_document
{
  std::unique_ptr<lunasvg::Document> document;
};

struct lunasvg_matrix
{
  lunasvg::Matrix matrix;
};

struct lunasvg_bitmap
{
  lunasvg::Bitmap bitmap;
};

struct lunasvg_box
{
  lunasvg::Box box;
};

lunasvg_document* lunasvg_document_load_from_data(const void* data, size_t size)
{
  if (!data || size == 0)
    return nullptr;

  std::unique_ptr<lunasvg::Document> document =
    lunasvg::Document::loadFromData(static_cast<const char*>(data), size);
  if (!document)
    return nullptr;

  return new lunasvg_document{std::move(document)};
}

void lunasvg_document_destroy(lunasvg_document* document)
{
  delete document;
}

void lunasvg_document_get_box(const lunasvg_document* document, lunasvg_box* box)
{
  box->box = document->document->box();
}

void lunasvg_document_set_matrix(lunasvg_document* document, const lunasvg_matrix* matrix)
{
  document->document->setMatrix(matrix->matrix);
}

void lunasvg_document_set_identity_matrix(lunasvg_document* document)
{
  document->document->setMatrix(lunasvg::Matrix());
}

void lunasvg_document_render(const lunasvg_document* document, lunasvg_bitmap* bitmap, const lunasvg_matrix* matrix)
{
  document->document->render(bitmap->bitmap, matrix->matrix);
}

lunasvg_matrix* lunasvg_matrix_create(void)
{
  return new lunasvg_matrix{};
}

void lunasvg_matrix_destroy(lunasvg_matrix* matrix)
{
  delete matrix;
}

void lunasvg_matrix_identity(lunasvg_matrix* matrix)
{
  matrix->matrix.identity();
}

void lunasvg_matrix_scale(lunasvg_matrix* matrix, double sx, double sy)
{
  matrix->matrix.scale(sx, sy);
}

void lunasvg_matrix_translate(lunasvg_matrix* matrix, double tx, double ty)
{
  matrix->matrix.translate(tx, ty);
}

void lunasvg_matrix_transform(lunasvg_matrix* matrix, double a, double b, double c, double d, double e, double f)
{
  matrix->matrix.transform(a, b, c, d, e, f);
}

lunasvg_bitmap* lunasvg_bitmap_create_with_data(uint8_t* data, uint32_t width, uint32_t height, uint32_t stride)
{
  return new lunasvg_bitmap{lunasvg::Bitmap(data, width, height, stride)};
}

void lunasvg_bitmap_destroy(lunasvg_bitmap* bitmap)
{
  delete bitmap;
}

lunasvg_box* lunasvg_box_create(void)
{
  return new lunasvg_box{};
}

void lunasvg_box_destroy(lunasvg_box* box)
{
  delete box;
}

void lunasvg_box_get_values(const lunasvg_box* box, double* x, double* y, double* w, double* h)
{
  if (x)
    *x = box->box.x;
  if (y)
    *y = box->box.y;
  if (w)
    *w = box->box.w;
  if (h)
    *h = box->box.h;
}

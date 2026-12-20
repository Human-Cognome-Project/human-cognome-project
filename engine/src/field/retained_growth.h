#pragma once

#include <algorithm>
#include <stdexcept>
#include <vector>

#include "field/prepared_capacity.h"
#include "taichi/program/ndarray.h"
#include "taichi/rhi/public_device.h"

namespace field::detail {
template<class Allocate>
void allocate_host(const char *name, std::size_t bytes, Allocate allocate) {
  try {
    allocate();
  } catch (const std::bad_alloc &) {
    throw HostAllocationError(name,bytes);
  }
}

template<class T>
void resize_host(std::vector<T> &storage, std::size_t count, const char *name) {
  allocate_host(name,count*sizeof(T),[&] { storage.resize(count); });
}

// The prepared layout stores each component contiguously. Growth changes the
// component stride while the live record numbers stay fixed.
template<class T>
void copy_retained_rows(const std::vector<T> &source, std::vector<T> &target,
                        std::size_t columns = 1, std::size_t target_columns = 0) {
  if (!target_columns) target_columns = columns;
  const auto old_stride = source.size() / columns;
  const auto stride = target.size() / target_columns;
  if (target_columns < columns || stride < old_stride ||
      source.size() % columns || target.size() % target_columns)
    throw std::logic_error("incompatible retained host extents");
  for (std::size_t column = 0; column < columns; ++column)
    std::copy_n(source.begin() + column * old_stride, old_stride,
                target.begin() + column * stride);
}

inline void copy_retained_array(const taichi::lang::Ndarray &source,
                                taichi::lang::Ndarray &target,
                                bool allow_extra_columns = false) {
  const auto from = source.get_device_allocation();
  const auto to = target.get_device_allocation();
  const auto &old_shape = source.shape;
  const auto &shape = target.shape;
  if (!from.device || from.device != to.device || from == to ||
      source.dtype != target.dtype || old_shape.size() != shape.size() ||
      old_shape.empty() || old_shape.size() > 2 ||
      (old_shape.size() == 2 && (old_shape.front() > shape.front() ||
       (!allow_extra_columns && old_shape.front() != shape.front()))) ||
      old_shape.back() > shape.back())
    throw std::logic_error("incompatible retained native extents");
  const auto element = source.get_element_size();
  const auto old_stride = old_shape.back() * element;
  const auto stride = shape.back() * element;
  const auto columns = old_shape.size() == 2 ? old_shape.front() : 1;
  if (stride == old_stride) {
    from.device->memcpy_internal(to.get_ptr(), from.get_ptr(), columns * stride);
    return;
  }
  for (int column = 0; column < columns; ++column)
    from.device->memcpy_internal(to.get_ptr(column * stride),
                                 from.get_ptr(column * old_stride), old_stride);
}
}  // namespace field::detail

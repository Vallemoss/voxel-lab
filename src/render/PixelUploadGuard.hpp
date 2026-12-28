// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
#pragma once
#include <glad/gl.h>
#include <array>
// Packed CPU rows must not inherit padding or skip state from another renderer.
struct PackedUpload {
 static constexpr std::array<GLenum,6> names{GL_UNPACK_ALIGNMENT,GL_UNPACK_ROW_LENGTH,GL_UNPACK_IMAGE_HEIGHT,GL_UNPACK_SKIP_PIXELS,GL_UNPACK_SKIP_ROWS,GL_UNPACK_SKIP_IMAGES};
 std::array<GLint,6> previous{};
 PackedUpload(){for(std::size_t i=0;i<names.size();++i){glGetIntegerv(names[i],&previous[i]);glPixelStorei(names[i],i==0?1:0);}}
 ~PackedUpload(){for(std::size_t i=0;i<names.size();++i)glPixelStorei(names[i],previous[i]);}
};

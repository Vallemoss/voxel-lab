// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#include "StatsOverlay.hpp"

bool StatsOverlay::refresh(const StatsPanel& panel) {
    GLint previousTexture = 0, previousBuffer = 0;
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture);
    glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &previousBuffer);
    const bool create = !texture;
    if (create) {
        glGenTextures(1, &texture);
        glGenFramebuffers(1, &buffer);
        if (!texture || !buffer) {
            release();
            return false;
        }
    }
    glBindTexture(GL_TEXTURE_2D, texture);
    if (create) {
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, panel.width, panel.height, 0,
                     GL_RGBA, GL_UNSIGNED_BYTE, panel.pixels.data());
    } else {
        glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, panel.width, panel.height,
                        GL_RGBA, GL_UNSIGNED_BYTE, panel.pixels.data());
    }
    glBindTexture(GL_TEXTURE_2D, previousTexture);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, buffer);
    if (create) glFramebufferTexture2D(GL_READ_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, texture, 0);
    const bool complete = glCheckFramebufferStatus(GL_READ_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
    glBindFramebuffer(GL_READ_FRAMEBUFFER, previousBuffer);
    if (!complete || glGetError() != GL_NO_ERROR) {
        release();
        return false;
    }
    return true;
}

void StatsOverlay::draw(int width, int height, bool large) const {
    const auto rect = statsPanelArea(width, height, large);
    if (!buffer || !rect.scale) return;
    // The game draws to a single-sample default framebuffer with scissoring off.
    glBindFramebuffer(GL_READ_FRAMEBUFFER, buffer);
    glBlitFramebuffer(0, StatsPanel::height, StatsPanel::width, 0,
                      rect.x, rect.y, rect.x + rect.scale*StatsPanel::width,
                      rect.y + rect.scale*StatsPanel::height, GL_COLOR_BUFFER_BIT, GL_NEAREST);
    glBindFramebuffer(GL_READ_FRAMEBUFFER, 0);
}

void StatsOverlay::release() {
    glDeleteFramebuffers(1, &buffer);
    glDeleteTextures(1, &texture);
    texture = buffer = 0;
}

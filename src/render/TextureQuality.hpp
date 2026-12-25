// SPDX-FileCopyrightText: 2026 Vallemoss
// SPDX-License-Identifier: LicenseRef-Voxel-Lab-Local-Use-1.1
// See LICENSE for local-use permissions and redistribution restrictions.

#pragma once
enum class TextureQuality { Low, Medium, High };
enum class AssetDensity { Environment, Character };
constexpr int textureSize(TextureQuality quality,AssetDensity density) {
    const int q=static_cast<int>(quality);
    if(q<0 || q>2)return 0;
    return (density==AssetDensity::Environment?16:32)*(1<<q);
}
constexpr bool textureQualityAvailable(TextureQuality quality,AssetDensity density=AssetDensity::Environment){
    return density==AssetDensity::Environment && textureSize(quality,density)>0;
}
constexpr const char* textureQualityName(TextureQuality quality){
    switch(quality){case TextureQuality::Low:return "low";case TextureQuality::Medium:return "medium";case TextureQuality::High:return "high";}
    return "invalid";
}

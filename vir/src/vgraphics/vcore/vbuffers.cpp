#include "vpch.h"
#include <type_traits>

#include "vgraphics/vcore/vopengl/vopenglbuffers.h"
#include "vgraphics/vmisc/vktx2.h"

#include "thirdparty/stb/stb_image.h"

namespace vir
{

namespace
{

// Helpers -------------------------------------------------------------------//

auto readFileData = []
(
    const std::string& filepath, 
    std::vector<unsigned char>& data
)
{
    std::ifstream file(filepath, std::ios::binary | std::ios::ate);
    if (!file)
        return false;
    std::streamoff size = file.tellg();
    if (size <= 0 || uint64_t(size) > UINT32_MAX) // create() takes a uint32_t
        return false;
    data.resize(size_t(size));
    file.seekg(0, std::ios::beg);
    return bool(file.read(reinterpret_cast<char*>(data.data()), size));
};

// Decodes image file data (.png, .jpg, .bmp, .tga, .gif, .hdr, ...) with
// stb_image into tightly packed texels of internalFormat. If internalFormat is
// Undefined, it is set to the file's own format: 8-bit with the file's
// channels or, for .hdr files, RGBA_SF_32 (alpha 1). If it is an AUTO_*
// format, it is set to the one TextureBuffer::resolveFormat gives for the
// file's own format, which for .hdr files is float with the file's channels
// (always RGB in practice). Other formats are reached by:
//   .hdr file, float format     stbi_loadf: linear values, nothing clipped
//                               (1 channel: average of R, G, B; 2: that and 1)
//   .hdr file, 8-bit format     stbi_load: stb's 8-bit version of the image
//                               (gamma 1/2.2, values above 1 clipped)
//   .hdr file, 32-bit uint      not supported: returns false
//   other file, float format    8-bit value/255, i.e. what a shader samples
//                               from the 8-bit normalized format
//   other file, 32-bit uint     8-bit value as is
// Rows go from the bottom row of the image up if bottomRowFirst (OpenGL's
// order for 2D textures, as stbi_set_flip_vertically_on_load(true) gives),
// and from the top row down otherwise (cube map faces)
auto readImageData = []
(
    const unsigned char* fileData,
    uint32_t size,
    bool bottomRowFirst,
    TextureBuffer::InternalFormat& internalFormat,
    std::vector<unsigned char>& texels,
    uint32_t& width,
    uint32_t& height
)
{
    using InternalFormat = TextureBuffer::InternalFormat;
    using DataType = TextureBuffer::DataType;
    if (fileData == nullptr || size == 0 || size > uint32_t(INT32_MAX))
        return false;
    const int length = int(size);
    const bool isHdr = stbi_is_hdr_from_memory(fileData, length) != 0;
    InternalFormat format = internalFormat;
    if (format == InternalFormat::Undefined && isHdr)
        format = InternalFormat::RGBA_SF_32;
    else if (TextureBuffer::isAuto(format))
    {
        // The file's own format, from its header: 8-bit normalized, or float
        // for .hdr files
        int w = 0, h = 0, channels = 0;
        if (!stbi_info_from_memory(fileData, length, &w, &h, &channels))
            return false;
        InternalFormat fileFormat =
            TextureBuffer::defaultInternalFormat(uint32_t(channels));
        if (isHdr)
            fileFormat = TextureBuffer::resolveFormat
            (
                InternalFormat::AUTO_SF_32,
                fileFormat
            );
        format = TextureBuffer::resolveFormat(format, fileFormat);
        if (format == InternalFormat::Undefined)
            return false;
    }
    const DataType dataType =
        format == InternalFormat::Undefined ?
        DataType::UnsignedChar :
        TextureBuffer::internalFormatToDataType.at(format);
    if (isHdr && dataType == DataType::UnsignedInt)
        return false;
    // 0 (format still Undefined): the file's own number of channels
    const int requestedChannels = int(TextureBuffer::nChannels(format));
    int w = 0, h = 0, fileChannels = 0;
    stbi_set_flip_vertically_on_load(bottomRowFirst);
    if (isHdr && dataType == DataType::Float)
    {
        std::unique_ptr<float, void(*)(void*)> data
        (
            stbi_loadf_from_memory
            (
                fileData,
                length,
                &w,
                &h,
                &fileChannels,
                requestedChannels
            ),
            stbi_image_free
        );
        if (data == nullptr)
            return false;
        const size_t nValues = size_t(w)*size_t(h)*size_t(requestedChannels);
        texels.resize(nValues*sizeof(float));
        std::memcpy(texels.data(), data.get(), texels.size());
    }
    else
    {
        std::unique_ptr<unsigned char, void(*)(void*)> data
        (
            stbi_load_from_memory
            (
                fileData,
                length,
                &w,
                &h,
                &fileChannels,
                requestedChannels
            ),
            stbi_image_free
        );
        if (data == nullptr)
            return false;
        const int channels =
            requestedChannels != 0 ? requestedChannels : fileChannels;
        if (format == InternalFormat::Undefined)
            format = TextureBuffer::defaultInternalFormat(uint32_t(channels));
        const unsigned char* src = data.get();
        const size_t nValues = size_t(w)*size_t(h)*size_t(channels);
        switch (dataType)
        {
            case DataType::UnsignedChar :
                texels.assign(src, src + nValues);
                break;
            case DataType::Float :
                texels.resize(nValues*sizeof(float));
                for (size_t i=0; i<nValues; i++)
                {
                    const float value = float(src[i])/255.0f;
                    std::memcpy(&texels[i*sizeof(float)], &value, sizeof(float));
                }
                break;
            case DataType::UnsignedInt :
                texels.resize(nValues*sizeof(uint32_t));
                for (size_t i=0; i<nValues; i++)
                {
                    const uint32_t value = src[i];
                    std::memcpy
                    (
                        &texels[i*sizeof(uint32_t)],
                        &value,
                        sizeof(uint32_t)
                    );
                }
                break;
            default :
                return false;
        }
    }
    internalFormat = format;
    width = uint32_t(w);
    height = uint32_t(h);
    return true;
};

// Cuts the six faces out of a horizontal cross (4:3, faces of width/4),
// decoded top row first:
//         +Y
//     -X  +Z  +X  -Z
//         -Y
void sliceHorizontalCross
(
    const std::vector<unsigned char>& texels,
    uint32_t width,
    uint32_t bytesPerTexel,
    std::vector<unsigned char> faces[6]
)
{
    const uint32_t n = width/4;
    static const uint32_t cells[6][2] = // {column, row}, row 0 at the top
        {{2,1}, {0,1}, {1,0}, {1,2}, {1,1}, {3,1}};
    const size_t faceRowBytes = size_t(n)*bytesPerTexel;
    const size_t imageRowBytes = size_t(width)*bytesPerTexel;
    for (int i=0; i<6; i++)
    {
        faces[i].resize(faceRowBytes*n);
        const unsigned char* src = texels.data() + 
            size_t(cells[i][1])*n*imageRowBytes + 
            size_t(cells[i][0])*faceRowBytes;
        for (uint32_t row=0; row<n; row++)
            std::memcpy
            (
                faces[i].data() + row*faceRowBytes,
                src + row*imageRowBytes,
                faceRowBytes
            );
    }
}

// Direction (not normalized) through the centre of texel (x, y) of face 
// 'face' (0-5: +X, -X, +Y, -Y, +Z, -Z) of an n x n cube map, rows counted
// from the top of the face, following OpenGL's face orientation rules
void cubeMapTexelDirection
(
    uint32_t face, uint32_t x, uint32_t y, uint32_t n, double d[3]
)
{
    const double s = 2.0*(x + 0.5)/n - 1.0;
    const double t = 2.0*(y + 0.5)/n - 1.0;
    switch (face)
    {
        case 0 :  d[0] =  1.0; d[1] =   -t; d[2] =   -s; break; // +X
        case 1 :  d[0] = -1.0; d[1] =   -t; d[2] =    s; break; // -X
        case 2 :  d[0] =    s; d[1] =  1.0; d[2] =    t; break; // +Y
        case 3 :  d[0] =    s; d[1] = -1.0; d[2] =   -t; break; // -Y
        case 4 :  d[0] =    s; d[1] =   -t; d[2] =  1.0; break; // +Z
        default : d[0] =   -s; d[1] =   -t; d[2] = -1.0; break; // -Z
    }
}

// Resamples an equirectangular panorama (2:1), decoded top row first, into
// six n x n faces. The panorama's horizontal axis is the longitude 
// atan2(x, z), with +Z at its centre and +X to the right of it, and its 
// vertical axis the latitude, with +Y at the top: in OpenGL's cube map 
// convention (and in the preview cross), the faces show the panorama 
// unmirrored. T is the component type. Components are interpolated 
// bilinearly (wrapping around horizontally, clamped at the poles), or taken
// from the nearest texel if !interpolate (integer formats)
template<typename T>
void resampleEquirectangular
(
    const std::vector<unsigned char>& texels,
    uint32_t width,
    uint32_t height,
    uint32_t channels,
    bool interpolate,
    uint32_t n,
    std::vector<unsigned char> faces[6]
)
{
    const double pi = 3.14159265358979323846;
    const size_t texelBytes = size_t(channels)*sizeof(T);
    auto texel = [&](int64_t x, int64_t y)->const unsigned char*
    {
        x = ((x % int64_t(width)) + width) % width;          // Wrap around
        y = std::min(std::max(y, int64_t(0)), int64_t(height)-1); // Clamp
        return texels.data() + (size_t(y)*width + size_t(x))*texelBytes;
    };
    auto load = [](const unsigned char* p, uint32_t c)->double
    {
        T v;
        std::memcpy(&v, p + c*sizeof(T), sizeof(T));
        return double(v);
    };
    auto store = [](double v, unsigned char* p, uint32_t c)
    {
        T value;
        if constexpr (std::is_floating_point_v<T>)
            value = T(v);
        else // Round to nearest, within the type's range
            value = T
            (
                std::min(std::max(v, 0.0), double(std::numeric_limits<T>::max()))
                + 0.5
            );
        std::memcpy(p + c*sizeof(T), &value, sizeof(T));
    };
    for (uint32_t face=0; face<6; face++)
    {
        faces[face].resize(size_t(n)*n*texelBytes);
        unsigned char* dst = faces[face].data();
        for (uint32_t y=0; y<n; y++)
            for (uint32_t x=0; x<n; x++, dst += texelBytes)
            {
                double d[3];
                cubeMapTexelDirection(face, x, y, n, d);
                const double r = std::sqrt(d[0]*d[0] + d[1]*d[1] + d[2]*d[2]);
                // Position in the panorama, in texels from its top-left corner
                const double px = (0.5 + std::atan2(d[0], d[2])/(2.0*pi))*width;
                const double py = (0.5 - std::asin(d[1]/r)/pi)*height;
                if (!interpolate)
                {
                    const unsigned char* p = 
                        texel(int64_t(std::floor(px)), int64_t(std::floor(py)));
                    std::memcpy(dst, p, texelBytes);
                    continue;
                }
                // Bilinear, between the four nearest texel centres
                const double fx = px - 0.5, fy = py - 0.5;
                const int64_t x0 = int64_t(std::floor(fx));
                const int64_t y0 = int64_t(std::floor(fy));
                const double ax = fx - double(x0), ay = fy - double(y0);
                const unsigned char* p00 = texel(x0,   y0);
                const unsigned char* p10 = texel(x0+1, y0);
                const unsigned char* p01 = texel(x0,   y0+1);
                const unsigned char* p11 = texel(x0+1, y0+1);
                for (uint32_t c=0; c<channels; c++)
                    store
                    (
                        (1-ay)*((1-ax)*load(p00, c) + ax*load(p10, c)) +
                           ay *((1-ax)*load(p01, c) + ax*load(p11, c)),
                        dst,
                        c
                    );
            }
    }
}

// The six faces (+X, -X, +Y, -Y, +Z, -Z, each top row first) of a cube map 
// held in a single image of internal format 'format', decoded top row first.
// The image's exact aspect ratio tells its layout:
//   4:3  horizontal cross,         faces of width/4, cut out as they are
//   2:1  equirectangular panorama, faces of width/4, resampled
// Any other aspect ratio (or a 2:1 image less than 4 texels wide) returns 
// false
bool facesFromImage
(
    const std::vector<unsigned char>& texels,
    uint32_t width,
    uint32_t height,
    TextureBuffer::InternalFormat format,
    std::vector<unsigned char> faces[6],
    uint32_t& faceSize
)
{
    using DataType = TextureBuffer::DataType;
    const uint64_t w = width, h = height;
    faceSize = width/4;
    if (faceSize == 0)
        return false;
    if (3*w == 4*h) // Horizontal cross
    {
        sliceHorizontalCross
        (
            texels, 
            width, 
            TextureBuffer::internalFormatToBytes.at(format), 
            faces
        );
        return true;
    }
    if (w != 2*h) // Neither a cross nor a panorama
        return false;
    const uint32_t channels = TextureBuffer::nChannels(format);
    const bool interpolate = !TextureBuffer::internalFormatToIsUnsigned.at(format);
    switch (TextureBuffer::internalFormatToDataType.at(format))
    {
        case DataType::UnsignedChar :
            resampleEquirectangular<uint8_t>
            (
                texels, width, height, channels, interpolate, faceSize, faces
            );
            return true;
        case DataType::UnsignedInt :
            resampleEquirectangular<uint32_t>
            (
                texels, width, height, channels, interpolate, faceSize, faces
            );
            return true;
        case DataType::Float :
            resampleEquirectangular<float>
            (
                texels, width, height, channels, interpolate, faceSize, faces
            );
            return true;
    }
    return false;
}

} // End of unnamed namespace

// Buffer base ---------------------------------------------------------------//

// Texture base --------------------------------------------------------------//

const std::unordered_map<TextureBuffer::InternalFormat, std::string> 
    TextureBuffer::internalFormatToName =
{
    {TextureBuffer::InternalFormat::Undefined, "Undefined"},
    {TextureBuffer::InternalFormat::R_UNI_8, "R uint 8-bit norm."},
    {TextureBuffer::InternalFormat::R_UI_8, "R uint 8-bit"},
    {TextureBuffer::InternalFormat::R_UI_32, "R uint 32-bit"},
    {TextureBuffer::InternalFormat::R_SF_32, "R float 32-bit"},
    {TextureBuffer::InternalFormat::RG_UNI_8, "RG uint 8-bit norm."},
    {TextureBuffer::InternalFormat::RG_UI_8, "RG uint 8-bit"},
    {TextureBuffer::InternalFormat::RG_UI_32, "RG uint 32-bit"},
    {TextureBuffer::InternalFormat::RG_SF_32, "RG float 32-bit"},
    {TextureBuffer::InternalFormat::RGB_UNI_8, "RGB uint 8-bit norm."},
    {TextureBuffer::InternalFormat::RGB_UI_8, "RGB uint 8-bit"},
    {TextureBuffer::InternalFormat::RGB_UI_32, "RGB uint 32-bit"},
    {TextureBuffer::InternalFormat::RGB_SF_32, "RGB float 32-bit"},
    {TextureBuffer::InternalFormat::RGBA_UNI_8, "RGBA uint 8-bit norm."},
    {TextureBuffer::InternalFormat::RGBA_UI_8, "RGBA uint 8-bit"},
    {TextureBuffer::InternalFormat::RGBA_UI_32, "RGBA uint 32-bit"},
    {TextureBuffer::InternalFormat::RGBA_SF_32, "RGBA float 32-bit"},
};

const std::unordered_map<TextureBuffer::InternalFormat, std::string> 
    TextureBuffer::internalFormatToShortName =
{
    {TextureBuffer::InternalFormat::Undefined, "undefined"},
    {TextureBuffer::InternalFormat::R_UNI_8, "r8"},
    {TextureBuffer::InternalFormat::R_UI_8, "r8ui"},
    {TextureBuffer::InternalFormat::R_UI_32, "r32ui"},
    {TextureBuffer::InternalFormat::R_SF_32, "r32f"},
    {TextureBuffer::InternalFormat::RG_UNI_8, "rg8"},
    {TextureBuffer::InternalFormat::RG_UI_8, "rg8ui"},
    {TextureBuffer::InternalFormat::RG_UI_32, "rg32ui"},
    {TextureBuffer::InternalFormat::RG_SF_32, "rg32f"},
    {TextureBuffer::InternalFormat::RGB_UNI_8, "rgba8"}, // rgb8 does not exist
    {TextureBuffer::InternalFormat::RGB_UI_8, "rgba8ui"}, // rgb8ui does not exist
    {TextureBuffer::InternalFormat::RGB_UI_32, "rgba32ui"}, // rgb32ui does not exist
    {TextureBuffer::InternalFormat::RGB_SF_32, "rgba32f"}, // rgb32f does not exist
    {TextureBuffer::InternalFormat::RGBA_UNI_8, "rgba8"},
    {TextureBuffer::InternalFormat::RGBA_UI_8, "rgba8ui"},
    {TextureBuffer::InternalFormat::RGBA_UI_32, "rgba32ui"},
    {TextureBuffer::InternalFormat::RGBA_SF_32, "rgba32f"},
};

const std::unordered_map<TextureBuffer::InternalFormat, bool> 
    TextureBuffer::internalFormatToIsUnsigned =
{
    {TextureBuffer::InternalFormat::Undefined, false},
    {TextureBuffer::InternalFormat::R_UNI_8, false}, // Normalized behaves like float
    {TextureBuffer::InternalFormat::R_UI_8, true},
    {TextureBuffer::InternalFormat::R_UI_32, true},
    {TextureBuffer::InternalFormat::R_SF_32, false},
    {TextureBuffer::InternalFormat::RG_UNI_8, false}, // Normalized behaves like float
    {TextureBuffer::InternalFormat::RG_UI_8, true},
    {TextureBuffer::InternalFormat::RG_UI_32, true},
    {TextureBuffer::InternalFormat::RG_SF_32, false},
    {TextureBuffer::InternalFormat::RGB_UNI_8, false}, // Normalized behaves like float
    {TextureBuffer::InternalFormat::RGB_UI_8, true},
    {TextureBuffer::InternalFormat::RGB_UI_32, true},
    {TextureBuffer::InternalFormat::RGB_SF_32, false},
    {TextureBuffer::InternalFormat::RGBA_UNI_8, false}, // Normalized behaves like float
    {TextureBuffer::InternalFormat::RGBA_UI_8, true},
    {TextureBuffer::InternalFormat::RGBA_UI_32, true},
    {TextureBuffer::InternalFormat::RGBA_SF_32, false},
};

const std::unordered_map<TextureBuffer::InternalFormat, TextureBuffer::DataType> 
    TextureBuffer::internalFormatToDataType =
{
    {TextureBuffer::InternalFormat::Undefined, TextureBuffer::DataType::UnsignedChar},
    {TextureBuffer::InternalFormat::R_UNI_8, TextureBuffer::DataType::UnsignedChar},
    {TextureBuffer::InternalFormat::R_UI_8, TextureBuffer::DataType::UnsignedChar},
    {TextureBuffer::InternalFormat::R_UI_32, TextureBuffer::DataType::UnsignedInt},
    {TextureBuffer::InternalFormat::R_SF_32, TextureBuffer::DataType::Float},
    {TextureBuffer::InternalFormat::RG_UNI_8, TextureBuffer::DataType::UnsignedChar},
    {TextureBuffer::InternalFormat::RG_UI_8, TextureBuffer::DataType::UnsignedChar},
    {TextureBuffer::InternalFormat::RG_UI_32, TextureBuffer::DataType::UnsignedInt},
    {TextureBuffer::InternalFormat::RG_SF_32, TextureBuffer::DataType::Float},
    {TextureBuffer::InternalFormat::RGB_UNI_8, TextureBuffer::DataType::UnsignedChar},
    {TextureBuffer::InternalFormat::RGB_UI_8, TextureBuffer::DataType::UnsignedChar},
    {TextureBuffer::InternalFormat::RGB_UI_32, TextureBuffer::DataType::UnsignedInt},
    {TextureBuffer::InternalFormat::RGB_SF_32, TextureBuffer::DataType::Float},
    {TextureBuffer::InternalFormat::RGBA_UNI_8, TextureBuffer::DataType::UnsignedChar},
    {TextureBuffer::InternalFormat::RGBA_UI_8, TextureBuffer::DataType::UnsignedChar},
    {TextureBuffer::InternalFormat::RGBA_UI_32, TextureBuffer::DataType::UnsignedInt},
    {TextureBuffer::InternalFormat::RGBA_SF_32, TextureBuffer::DataType::Float},
};

const std::unordered_map<TextureBuffer::InternalFormat, uint32_t> 
    TextureBuffer::internalFormatToBytes =
{
    {TextureBuffer::InternalFormat::Undefined,  0},
    {TextureBuffer::InternalFormat::R_UNI_8,    1},
    {TextureBuffer::InternalFormat::R_UI_8,     1},
    {TextureBuffer::InternalFormat::R_UI_32,    4},
    {TextureBuffer::InternalFormat::R_SF_32,    4},
    {TextureBuffer::InternalFormat::RG_UNI_8,   2},
    {TextureBuffer::InternalFormat::RG_UI_8,    2},
    {TextureBuffer::InternalFormat::RG_UI_32,   8},
    {TextureBuffer::InternalFormat::RG_SF_32,   8},
    {TextureBuffer::InternalFormat::RGB_UNI_8,  3},
    {TextureBuffer::InternalFormat::RGB_UI_8,   3},
    {TextureBuffer::InternalFormat::RGB_UI_32,  12},
    {TextureBuffer::InternalFormat::RGB_SF_32,  12},
    {TextureBuffer::InternalFormat::RGBA_UNI_8, 4},
    {TextureBuffer::InternalFormat::RGBA_UI_8,  4},
    {TextureBuffer::InternalFormat::RGBA_UI_32, 16},
    {TextureBuffer::InternalFormat::RGBA_SF_32, 16},
};

TextureBuffer::InternalFormat TextureBuffer::resolveFormat
(
    InternalFormat internalFormat,
    InternalFormat fileFormat
)
{
    if (internalFormat == InternalFormat::Undefined)
        return fileFormat;
    if (!isAuto(internalFormat))
        return internalFormat;
    uint32_t channels = nChannels(fileFormat);
    if (channels == 0) // fileFormat is Undefined (or AUTO_*)
        return InternalFormat::Undefined;
    // Rows: components (8-bit normalized, 8-bit uint, 32-bit uint, float).
    // Columns: number of channels - 1
    static const InternalFormat formats[4][4] =
    {
        {
            InternalFormat::R_UNI_8,  InternalFormat::RG_UNI_8,
            InternalFormat::RGB_UNI_8, InternalFormat::RGBA_UNI_8
        },
        {
            InternalFormat::R_UI_8,  InternalFormat::RG_UI_8,
            InternalFormat::RGB_UI_8, InternalFormat::RGBA_UI_8
        },
        {
            InternalFormat::R_UI_32,  InternalFormat::RG_UI_32,
            InternalFormat::RGB_UI_32, InternalFormat::RGBA_UI_32
        },
        {
            InternalFormat::R_SF_32,  InternalFormat::RG_SF_32,
            InternalFormat::RGB_SF_32, InternalFormat::RGBA_SF_32
        }
    };
    int components = 0;
    bool noRgb = true;
    switch (internalFormat)
    {
        case InternalFormat::AUTO_UNI_8 :        noRgb = false; [[fallthrough]];
        case InternalFormat::AUTO_UNI_8_NO_RGB : components = 0; break;
        case InternalFormat::AUTO_UI_8 :         noRgb = false; [[fallthrough]];
        case InternalFormat::AUTO_UI_8_NO_RGB :  components = 1; break;
        case InternalFormat::AUTO_UI_32 :        noRgb = false; [[fallthrough]];
        case InternalFormat::AUTO_UI_32_NO_RGB : components = 2; break;
        case InternalFormat::AUTO_SF_32 :        noRgb = false; [[fallthrough]];
        case InternalFormat::AUTO_SF_32_NO_RGB : components = 3; break;
        default : // AUTO_NO_RGB: the file's own components
            switch (internalFormatToDataType.at(fileFormat))
            {
                case DataType::UnsignedChar :
                    components = internalFormatToIsUnsigned.at(fileFormat) ?
                        1 : 0;
                    break;
                case DataType::UnsignedInt :
                    components = 2;
                    break;
                case DataType::Float :
                    components = 3;
                    break;
            }
            break;
    }
    if (noRgb && channels == 3)
        channels = 4;
    return formats[components][channels-1];
}

const std::unordered_map<TextureBuffer::WrapMode, std::string>
    TextureBuffer::wrapModeToName =
{
    {TextureBuffer::WrapMode::MirroredRepeat, "Mirror & repeat"},
    {TextureBuffer::WrapMode::Repeat, "Repeat"},
    {TextureBuffer::WrapMode::ClampToEdge, "Clamp to edge"},
    {TextureBuffer::WrapMode::ClampToBorder, "Clamp to border"}
};

const std::unordered_map<TextureBuffer::FilterMode, std::string> 
    TextureBuffer::filterModeToName =
{
    {TextureBuffer::FilterMode::LinearMipmapLinear, "Linear, mipmap-linear"},
    {TextureBuffer::FilterMode::NearestMipmapLinear, "Nearest, mipmap-linear"},
    {TextureBuffer::FilterMode::LinearMipmapNearest, "Linear, mipmap-nearest"},
    {TextureBuffer::FilterMode::NearestMipmapNearest,"Nearest, mipmap-nearest"},
    {TextureBuffer::FilterMode::Linear, "Linear"},
    {TextureBuffer::FilterMode::Nearest, "Nearest"}
};

#define ENFORCE_CHANNEL_FORMAT_CONSISTENCY                                  \
    if (internalFormat != InternalFormat::Undefined)                        \
        nChannels = TextureBuffer2D::nChannels(internalFormat);             \
    else                                                                    \
        internalFormat = TextureBuffer2D::defaultInternalFormat(nChannels); \

// Texture2D -----------------------------------------------------------------//

UniquePtr<TextureBuffer2D> TextureBuffer2D::create
(
    const unsigned char* data, 
    uint32_t width,
    uint32_t height,
    InternalFormat internalFormat
)
{
    if (!GlobalPtr<Window>::valid())
        return nullUniquePtr<TextureBuffer2D>();
    try
    {
        switch(Window::instance()->context()->type())
        {
            case (GraphicsContext::Type::OpenGL) :
                return makeUnique<OpenGLTextureBuffer2D>
                (
                    data, 
                    width, 
                    height,
                    internalFormat
                );
        }
    }
    catch(...){}
    return nullUniquePtr<TextureBuffer2D>();
}

UniquePtr<TextureBuffer2D> TextureBuffer2D::create
(
    const unsigned char* fileData, 
    uint32_t size,
    InternalFormat internalFormat
)
{
    if (!GlobalPtr<Window>::valid())
        return nullUniquePtr<TextureBuffer2D>();
    // If file is .ktx2, use ktx2 decoder
    if (isKtx2(fileData, size))
    {
        ktx2::Texture ktx;
        InternalFormat requestedFormat = internalFormat;
        InternalFormat actualFormat = InternalFormat::Undefined;
        std::string error;
        if 
        (
            !decodeKtx2
            (
                fileData, 
                size, 
                ktx2::Kind::Texture2D, 
                requestedFormat, 
                ktx, 
                actualFormat, 
                &error
            )
        )
            return nullUniquePtr<TextureBuffer2D>();
        return TextureBuffer2D::create
        (
            ktx.levels[0].data(),
            ktx.width,
            ktx.height,
            actualFormat // requestedFormat, resolved if Undefined or AUTO_*
        );
    }
    // else if file is .png/.jpg/.bmp/.hdr/..., use stbi
    try
    {
        std::vector<unsigned char> texels;
        uint32_t width = 0, height = 0;
        if
        (
            !readImageData
            (
                fileData,
                size,
                true, // bottom row first, as OpenGL expects for 2D textures
                internalFormat,
                texels,
                width,
                height
            )
        )
            return nullUniquePtr<TextureBuffer2D>();
        return TextureBuffer2D::create
        (
            texels.data(),
            width,
            height,
            internalFormat
        );
    }
    catch (...) // bad_alloc on absurdly large images
    {
        return nullUniquePtr<TextureBuffer2D>();
    }
}

UniquePtr<TextureBuffer2D> TextureBuffer2D::create
(
    std::string filepath, 
    InternalFormat internalFormat
)
{
    if (!GlobalPtr<Window>::valid())
        return nullUniquePtr<TextureBuffer2D>();
    std::vector<unsigned char> fileData;
    try
    {
        if (!readFileData(filepath, fileData))
            return nullUniquePtr<TextureBuffer2D>();
    }
    catch(...) // bad_alloc on absurdly large files
    {
        return nullUniquePtr<TextureBuffer2D>();
    }
    return TextureBuffer2D::create
    (
        fileData.data(), 
        uint32_t(fileData.size()), 
        internalFormat
    );
}

uint64_t TextureBuffer2D::maxMemoryFootprint() const
{
    return (uint64_t)width_*
           (uint64_t)height_*
           (uint64_t)internalFormatToBytes.at(internalFormat_)*
           (4./3.); // Account for mipmaps (in 2D, the mipmaps are 1./3. of
                    // of the total base texture size as it converges like
                    // 1/(2^n)^2)
}

// AnimatedTexture2D ---------------------------------------------------------//

AnimatedTextureBuffer2D::AnimatedTextureBuffer2D() : 
TextureBuffer2D(),
time_(0),
frameIndex_(0),
frame_(nullptr),
frames_(0),
isFrameOwner_(true),
frameDuration_(1.0f/60)
{}

AnimatedTextureBuffer2D::AnimatedTextureBuffer2D
(
    const unsigned char* data, 
    uint32_t width,
    uint32_t height,
    uint32_t nFrames,
    InternalFormat internalFormat
) :
TextureBuffer2D(data, width, height, internalFormat),
time_(0),
frameIndex_(0),
frame_(nullptr),
frames_(0),
isFrameOwner_(true),
frameDuration_(1.0f/60)
{
    frames_.resize(nFrames);
}

AnimatedTextureBuffer2D::AnimatedTextureBuffer2D
(
    std::vector<TextureBuffer2D*>& frames,
    bool gainFrameOwnership
) :
TextureBuffer2D(),
time_(0),
frameIndex_(0),
frame_(nullptr),
frames_(frames),
isFrameOwner_(gainFrameOwnership),
frameDuration_(1.0f/60)
{
    if (frames.size() == 0)
        throw std::runtime_error
        (
R"(vbuffers.cpp - AnimatedTextureBuffer2D(std::vector<TextureBuffer2D*>&, bool) 
- Cannot construct from empty array of frames)"
        );
    // Ensure consistency between frames
    bool firstFrame = true;
    for (auto* frame : frames_)
    {
        if (firstFrame)
        {
            width_ = frame->width();
            height_ = frame->height();
            internalFormat_ = frame->internalFormat();
            firstFrame = false;
        }
        else if 
        (
            frame->width() != width_ || 
            frame->height() != height_ || 
            frame->internalFormat() != internalFormat_
        )
        {
            throw std::runtime_error(
R"(vbuffers.cpp - AnimatedTextureBuffer2D(std::vector<TextureBuffer2D*>&, bool) 
- Cannot construct because not all frames have same width, height or internal 
format)"
            );
        }
    }
    frame_ = frames_[frameIndex_];
}

AnimatedTextureBuffer2D::~AnimatedTextureBuffer2D()
{
    frame_ = nullptr;
    if (!isFrameOwner_)
        return;
    for (auto* frame : frames_)
    {
        delete frame;
        frame = nullptr;
    }
    frames_.resize(0);
}

UniquePtr<AnimatedTextureBuffer2D> AnimatedTextureBuffer2D::create
(
    std::string filepath, 
    InternalFormat internalFormat
)
{
    unsigned char* fileData = nullptr;
    uint32_t size = 0;
    try
    {
        std::ifstream fileDataStream
        (
            filepath, std::ios::binary | std::ios::in
        );
        fileDataStream.seekg(0, std::ios::end);
        size = fileDataStream.tellg();
        fileDataStream.seekg(0, std::ios::beg);
        fileData = new unsigned char[size];
        fileDataStream.read((char*)fileData, size);
        fileDataStream.close();
    }
    catch(...)
    {
        if (fileData != nullptr)
            delete[] fileData;
        return nullUniquePtr<AnimatedTextureBuffer2D>();
    }
    auto buffer = AnimatedTextureBuffer2D::create
    (
        fileData,
        size,
        internalFormat
    );
    if (fileData != nullptr)
        delete[] fileData;
    return buffer;
}

UniquePtr<AnimatedTextureBuffer2D> AnimatedTextureBuffer2D::create
(
    const unsigned char* fileData, 
    uint32_t size,
    InternalFormat internalFormat
)
{
    if (!GlobalPtr<Window>::valid())
        return nullUniquePtr<AnimatedTextureBuffer2D>();
    // stb_image decodes GIFs to 8-bit RGBA, and that data is uploaded as is,
    // so only 8-bit formats are supported
    internalFormat = resolveFormat(internalFormat, InternalFormat::RGBA_UNI_8);
    if (internalFormatToDataType.at(internalFormat) != DataType::UnsignedChar)
        return nullUniquePtr<AnimatedTextureBuffer2D>();
    unsigned char* data = nullptr;
    int* delays = nullptr;
    UniquePtr<AnimatedTextureBuffer2D> buffer;
    try
    {
        // Unpack raw gif data in memory
        int width = 0, height = 0, nFrames = 0, nChannels = 0;
        stbi_set_flip_vertically_on_load(true);
        data = stbi_load_gif_from_memory
        (
            fileData,
            size,
            &delays, // in ms, might be 0
            &width,
            &height,
            &nFrames,
            &nChannels,
            TextureBuffer::nChannels(internalFormat)
        );
        if (fileData == nullptr || data == nullptr)
            throw std::runtime_error
            (
                "AnimatedTextureBuffer2D::create - Invalid data"
            );
        ENFORCE_CHANNEL_FORMAT_CONSISTENCY
        
        switch(Window::instance()->context()->type())
        {
            case (GraphicsContext::Type::OpenGL) :
                buffer = makeUnique<OpenGLAnimatedTextureBuffer2D>
                (
                    data,
                    width,
                    height,
                    nFrames,
                    internalFormat
                );
        }
        // Set overall duration (individual frame durations are not currently
        // stored)
        float duration = 0.f;
        for (int i=0; i<nFrames ;i++)
            duration += std::max(float(delays[i]/1000.0f), 0.01f);
        buffer->setDuration(duration);
        
        if (data != nullptr)
            stbi_image_free(data);
        if (delays != nullptr)
            stbi_image_free(delays);
    }
    catch(...)
    {
        if (data != nullptr)
            stbi_image_free(data);
        if (delays != nullptr)
            stbi_image_free(delays);
    }
    return buffer;
}

UniquePtr<AnimatedTextureBuffer2D> AnimatedTextureBuffer2D::create
(
    const unsigned char* data, 
    uint32_t width,
    uint32_t height,
    uint32_t nFrames,
    InternalFormat internalFormat
)
{
    if (!GlobalPtr<Window>::valid())
        return nullUniquePtr<AnimatedTextureBuffer2D>();
    try
    {
        switch(Window::instance()->context()->type())
        {
            case (GraphicsContext::Type::OpenGL) :
                return makeUnique<OpenGLAnimatedTextureBuffer2D>
                (
                    data, 
                    width, 
                    height,
                    nFrames,
                    internalFormat
                );
        }
    }
    catch(...){}
    return nullUniquePtr<AnimatedTextureBuffer2D>();
}

UniquePtr<AnimatedTextureBuffer2D> AnimatedTextureBuffer2D::create
(
    std::vector<TextureBuffer2D*>& frames,
    bool gainFrameOwnership
)
{
    if (!GlobalPtr<Window>::valid())
        return nullUniquePtr<AnimatedTextureBuffer2D>();
    try
    {
        switch(Window::instance()->context()->type())
        {
            case (GraphicsContext::Type::OpenGL) :
                return makeUnique<OpenGLAnimatedTextureBuffer2D>
                (
                    frames, gainFrameOwnership
                );
        }
    }
    catch(...){}
    return nullUniquePtr<AnimatedTextureBuffer2D>();
}

uint64_t AnimatedTextureBuffer2D::maxMemoryFootprint() const
{
    // Frames not owned by this animation (e.g., Texture2D resources) are
    // accounted for by their owners
    if (!isFrameOwner_)
        return 0;
    return  (uint64_t)frames_.size()*
            (uint64_t)width_*
            (uint64_t)height_*
            (uint64_t)internalFormatToBytes.at(internalFormat_)*
            (4./3.); // Account for mipmaps (in 2D, the mipmaps are 1./3. of
                     // of the total base texture size as it converges like
                     // 1/(2^n)^2)
}

TextureBuffer2D* AnimatedTextureBuffer2D::nextFrame() 
{
    if (frames_.size() == 0)
        return nullptr;
    ++frameIndex_;
    time_ += frameDuration_;
    frameIndex_ %= frames_.size();
    frame_ = frames_[frameIndex_];
    return frame_;
}

TextureBuffer2D* AnimatedTextureBuffer2D::previousFrame() 
{
    if (frames_.size() == 0)
        return nullptr;
    --frameIndex_;
    time_ -= frameDuration_;
    // It's an unsigned int so it overflows when <0
    if (frameIndex_ > frames_.size())
        frameIndex_ = frames_.size()-1;
    frame_ = frames_[frameIndex_];
    return frame_;
}

int AnimatedTextureBuffer2D::frameId() const
{
    if (frame_ == nullptr)
        return -1;
    return frame_->id();
}

void AnimatedTextureBuffer2D::setFrameIndex(uint32_t index)
{
    if (frames_.size() == 0)
        return;
    frameIndex_ = index % frames_.size();
    time_ = frameIndex_*frameDuration_;
    frame_ = frames_[frameIndex_];
}

void AnimatedTextureBuffer2D::setTime(float time)
{
    if (frames_.size() == 0)
        return;
    frameIndex_ = (int)std::floor(time/frameDuration_) % frames_.size();
    time_ = time;
    float duration = frames_.size()*frameDuration_;
    if (time_ > duration)
        time_ -= std::floor(time/duration)*duration;
    frame_ = frames_[frameIndex_];
}

void AnimatedTextureBuffer2D::setFrameDuration(float dt)
{
    if (dt == 0)
        return;
    float d = dt/frameDuration_;
    frameDuration_*=d;
    time_*=d;
}

void AnimatedTextureBuffer2D::setFps(float fps)
{
    setFrameDuration(1.f/fps);
}

void AnimatedTextureBuffer2D::setDuration(float t)
{
    if (frames_.size() == 0)
        return;
    int frameIndex0 = frameIndex_;
    setFrameDuration(t/frames_.size());
    setFrameIndex(frameIndex0);
}

void AnimatedTextureBuffer2D::advanceTime(float dt)
{
    setTime(time_+dt);
}

// CubeMap -------------------------------------------------------------------//

// One file holding all six faces: a KTX2 cube map, or an image with a 4:3 cross
// or a 2:1 panorama
UniquePtr<CubeMapBuffer> CubeMapBuffer::create
(
    std::string filepath,
    InternalFormat internalFormat
)
{
    if (!GlobalPtr<Window>::valid())
        return nullUniquePtr<CubeMapBuffer>();
    std::vector<unsigned char> fileData;
    try
    {
        if (!readFileData(filepath, fileData))
            return nullUniquePtr<CubeMapBuffer>();
    }
    catch(...) // bad_alloc on absurdly large files
    {
        return nullUniquePtr<CubeMapBuffer>();
    }
    return CubeMapBuffer::create
    (
        fileData.data(),
        uint32_t(fileData.size()),
        internalFormat
    );
}

UniquePtr<CubeMapBuffer> CubeMapBuffer::create
(
    const unsigned char* fileData,
    uint32_t size,
    InternalFormat internalFormat
)
{
    if (!GlobalPtr<Window>::valid())
        return nullUniquePtr<CubeMapBuffer>();
    if (!isKtx2(fileData, size)) // Cross (4:3) or panorama image (2:1), see 
                                 // facesFromImage
    {
        try
        {
            std::vector<unsigned char> texels, faces[6];
            uint32_t width = 0, height = 0, faceSize = 0;
            if
            (
                !readImageData
                (
                    fileData, size, false, internalFormat, texels, width, height
                ) ||
                !facesFromImage
                (
                    texels, width, height, internalFormat, faces, faceSize
                )
            )
                return nullUniquePtr<CubeMapBuffer>();
            std::vector<unsigned char>().swap(texels); // Free before upload
            const unsigned char* faceData[6];
            for (int i=0; i<6; i++)
                faceData[i] = faces[i].data();
            return CubeMapBuffer::create
            (
                faceData, faceSize, faceSize, internalFormat
            );
        }
        catch (...) // bad_alloc on absurdly large images
        {
            return nullUniquePtr<CubeMapBuffer>();
        }
    }
    // Else it is KTX2
    ktx2::Texture ktx;
    InternalFormat actualFormat = InternalFormat::Undefined;
    std::string error;
    if
    (
        !decodeKtx2
        (
            fileData,
            size,
            ktx2::Kind::CubeMap,
            internalFormat,
            ktx,
            actualFormat,
            &error
        )
    )
        return nullUniquePtr<CubeMapBuffer>();
    // The six faces are stored one after the other in the base level
    const size_t faceSize = ktx.levels[0].size()/6;
    const unsigned char* faceData[6];
    for (int i=0; i<6; i++)
        faceData[i] = ktx.levels[0].data() + i*faceSize;
    return CubeMapBuffer::create
    (
        faceData,
        ktx.width,
        ktx.height,
        actualFormat
    );
}

//----------------------------------------------------------------------------//
// Six image files, one per face

UniquePtr<CubeMapBuffer> CubeMapBuffer::create
(
    std::string filepaths[6],
    InternalFormat internalFormat
)
{
    if (!GlobalPtr<Window>::valid())
        return nullUniquePtr<CubeMapBuffer>();
    std::vector<unsigned char> fileData[6];
    const unsigned char* data[6];
    uint32_t size[6];
    try
    {
        for (int i=0; i<6; i++)
        {
            if (!readFileData(filepaths[i], fileData[i]))
                return nullUniquePtr<CubeMapBuffer>();
            data[i] = fileData[i].data();
            size[i] = uint32_t(fileData[i].size());
        }
    }
    catch(...) // bad_alloc on absurdly large files
    {
        return nullUniquePtr<CubeMapBuffer>();
    }
    return CubeMapBuffer::create(data, size, internalFormat);
}

UniquePtr<CubeMapBuffer> CubeMapBuffer::create
(
    const unsigned char* fileData[6],
    uint32_t size[6],
    InternalFormat internalFormat
)
{
    if (!GlobalPtr<Window>::valid())
        return nullUniquePtr<CubeMapBuffer>();
    // Decoded faces, each starting from its top row as OpenGL expects for
    // cube maps. The first face sets the internal format (unless one was
    // requested), and the following faces are converted to it
    std::vector<unsigned char> faces[6];
    uint32_t width0 = 0, height0 = 0;
    try
    {
        for (int i=0; i<6; i++)
        {
            uint32_t width = 0, height = 0;
            if (isKtx2(fileData[i], size[i])) // KTX2 file of a 2D texture
            {
                ktx2::Texture ktx;
                InternalFormat actualFormat = InternalFormat::Undefined;
                std::string error;
                if
                (
                    !decodeKtx2
                    (
                        fileData[i],
                        size[i],
                        ktx2::Kind::Texture2D,
                        internalFormat,
                        ktx,
                        actualFormat,
                        &error,
                        // The file holds a 2D texture, which by default comes
                        // back bottom row first (OpenGL's order for 2D
                        // textures). As a cube map face it needs the top row
                        // first instead (OpenGL's order for faces)
                        ktx2::RowOrder::TopRowFirst
                    )
                )
                    return nullUniquePtr<CubeMapBuffer>();
                internalFormat = actualFormat;
                width = ktx.width;
                height = ktx.height;
                faces[i] = std::move(ktx.levels[0]);
            }
            else // .png, .jpg, .hdr, ...: stb_image, see readImageData
            {
                if
                (
                    !readImageData
                    (
                        fileData[i],
                        size[i],
                        false, // top row first, as OpenGL expects for faces
                        internalFormat,
                        faces[i],
                        width,
                        height
                    )
                )
                    return nullUniquePtr<CubeMapBuffer>();
            }
            if (i == 0)
            {
                if (width != height) // Cube map faces must be square
                    return nullUniquePtr<CubeMapBuffer>();
                width0 = width;
                height0 = height;
            }
            else if (width != width0 || height != height0)
                return nullUniquePtr<CubeMapBuffer>();
        }
    }
    catch(...)
    {
        return nullUniquePtr<CubeMapBuffer>();
    }
    const unsigned char* faceData[6];
    for (int i=0; i<6; i++)
        faceData[i] = faces[i].data();
    return CubeMapBuffer::create(faceData, width0, height0, internalFormat);
}

UniquePtr<CubeMapBuffer> CubeMapBuffer::create
(
    const unsigned char* faceData[6], 
    uint32_t width,
    uint32_t height,
    InternalFormat internalFormat
)
{
    if (!GlobalPtr<Window>::valid())
        return nullUniquePtr<CubeMapBuffer>();
    try
    {
        switch(Window::instance()->context()->type())
        {
            case (GraphicsContext::Type::OpenGL) :
                return makeUnique<OpenGLCubeMapBuffer>
                (
                    faceData, 
                    width, 
                    height,
                    internalFormat
                );
        }
    }
    catch(...){}
    return nullUniquePtr<CubeMapBuffer>();
}

bool CubeMapBuffer::validFace(const TextureBuffer2D* face)
{
    auto isPowerOfTwo = [](uint32_t x)->bool{return(x!=0)&&((x&(x-1))==0);};
    if (face->width() != face->height())
        return false;
    if (!isPowerOfTwo(face->width()) || !isPowerOfTwo(face->height()))
        return false;
    return true;
}

bool CubeMapBuffer::validFaces(const TextureBuffer2D* faces[6])
{
    auto width = faces[0]->width();
    auto height = faces[0]->height();
    if (width != height)
        return false;
    for (uint32_t i=0; i<6; i++)
    {
        if (faces[i]->width() != width || faces[i]->height() != height)
            return false;
        if (!validFace(faces[i]))
            return false;
    }
    return true;
}

uint64_t CubeMapBuffer::maxMemoryFootprint() const
{
    return  (uint64_t)width_*
            (uint64_t)height_*
            (uint64_t)internalFormatToBytes.at(internalFormat_)*
            (8l); // 6 faces, each 4/3 of the base size to account for 
                  // mipmaps, so 6*4/3 = 8
}

// Texture3D -----------------------------------------------------------------//

UniquePtr<TextureBuffer3D> TextureBuffer3D::create
(
    const unsigned char* data, 
    uint32_t width,
    uint32_t height,
    uint32_t depth,
    InternalFormat internalFormat
)
{
    if (!GlobalPtr<Window>::valid())
        return nullUniquePtr<TextureBuffer3D>();
    try
    {
        switch(Window::instance()->context()->type())
        {
            case (GraphicsContext::Type::OpenGL) :
                return makeUnique<OpenGLTextureBuffer3D>
                (
                    data, 
                    width, 
                    height,
                    depth,
                    internalFormat
                );
        }
    }
    catch(...){}
    return nullUniquePtr<TextureBuffer3D>();
}

UniquePtr<TextureBuffer3D> TextureBuffer3D::create
(
    const unsigned char* fileData, 
    uint32_t size,
    InternalFormat internalFormat
)
{
    if (!GlobalPtr<Window>::valid())
        return nullUniquePtr<TextureBuffer3D>();
    if (isKtx2(fileData, size))
    {
        ktx2::Texture ktx;
        InternalFormat requestedFormat = internalFormat;
        InternalFormat actualFormat = InternalFormat::Undefined;
        std::string error;
        if 
        (
            !decodeKtx2
            (
                fileData, 
                size, 
                ktx2::Kind::Texture3D, 
                requestedFormat, 
                ktx, 
                actualFormat, 
                &error
            )
        )
            return nullUniquePtr<TextureBuffer3D>();
        return TextureBuffer3D::create
        (
            ktx.levels[0].data(),
            ktx.width,
            ktx.height,
            ktx.depth,
            actualFormat // requestedFormat, resolved if Undefined or AUTO_*
        );
    }
    return nullUniquePtr<TextureBuffer3D>();
}


UniquePtr<TextureBuffer3D> TextureBuffer3D::create
(
    std::string filepath, 
    InternalFormat internalFormat
)
{
    if (!GlobalPtr<Window>::valid())
        return nullUniquePtr<TextureBuffer3D>();
    std::vector<unsigned char> fileData;
    try
    {
        if (!readFileData(filepath, fileData))
            return nullUniquePtr<TextureBuffer3D>();
    }
    catch(...) // bad_alloc on absurdly large files
    {
        return nullUniquePtr<TextureBuffer3D>();
    }
    return TextureBuffer3D::create
    (
        fileData.data(), 
        uint32_t(fileData.size()), 
        internalFormat
    );
}

uint32_t TextureBuffer3D::maxSideSize()
{
    if (!GlobalPtr<Window>::valid())
        return 0;
    try
    {
        switch(Window::instance()->context()->type())
        {
            case (GraphicsContext::Type::OpenGL) :
                return OpenGLTextureBuffer3D::maxSideSize();
        }
    }
    catch(...){}
    return 0;
}

uint64_t TextureBuffer3D::maxMemoryFootprint() const
{
    return  (uint64_t)width_*
            (uint64_t)height_*
            (uint64_t)depth_*
            (uint64_t)internalFormatToBytes.at(internalFormat_)*
            (8./7.); // Account for mipmaps (in 3D, the mipmaps are 1./7. of
                     // of the total base texture size as it converges like
                     // 1/(2^n)^3)
}

// Framebuffer ---------------------------------------------------------------//

Framebuffer* Framebuffer::activeOne_ = nullptr;

UniquePtr<Framebuffer> Framebuffer::create
(
    uint32_t width, 
    uint32_t height,
    TextureBuffer::InternalFormat format
)
{
    if (!GlobalPtr<Window>::valid())
        return nullUniquePtr<Framebuffer>();
    try
    {
        switch(Window::instance()->context()->type())
        {
            case (GraphicsContext::Type::OpenGL) :
                return makeUnique<OpenGLFramebuffer>(width, height, format);
        }
    }
    catch(...){}
    return nullUniquePtr<Framebuffer>();
}

// Vertex Buffer layout ------------------------------------------------------//

VertexBufferLayout::VertexBufferLayout
(
    const std::initializer_list<VertexBufferLayout::Element>& elements
) :
stride_(0),
elements_(elements)
{
    int location = 0;
    for (Element& e : elements_)
    {
        e.offset = stride_;
        e.location = location;
        stride_ += e.attribute.size;
        location += 1;
    }
}

// Vertex Buffer -------------------------------------------------------------//

UniquePtr<VertexBuffer> VertexBuffer::create(float* vertices, uint32_t size)
{
    if (!GlobalPtr<Window>::valid())
        return nullUniquePtr<VertexBuffer>();
    try
    {
        switch(Window::instance()->context()->type())
        {
            case (GraphicsContext::Type::OpenGL) :
                return makeUnique<OpenGLVertexBuffer>(vertices, size);
        }
    }
    catch(...){}
    return nullUniquePtr<VertexBuffer>();
}

VertexBuffer::~VertexBuffer()
{
    //if (layout_ != nullptr)
    //    delete layout_;
    for (VertexArray* va : vertexArrays_)
    {
        va->unbindVertexBuffer(this);
    }
}

void VertexBuffer::setLayout
(
    const std::initializer_list<VertexBufferLayout::Element>& elements
)
{
    layout_ = makeUnique<VertexBufferLayout>(elements);
    setLayout(*layout_);
}

void VertexBuffer::setLayout()
{
    if (layout_.valid())
        setLayout(*layout_);
}

// Index buffer --------------------------------------------------------------//

UniquePtr<IndexBuffer> IndexBuffer::create(uint32_t* indices, uint32_t size)
{
    if (!GlobalPtr<Window>::valid())
        return nullUniquePtr<IndexBuffer>();
    try
    {
        switch(Window::instance()->context()->type())
        {
            case (GraphicsContext::Type::OpenGL) :
                return makeUnique<OpenGLIndexBuffer>(indices, size);
        }
    }
    catch(...){}
    return nullUniquePtr<IndexBuffer>();
}

IndexBuffer::~IndexBuffer()
{
    for (VertexArray* va : vertexArrays_)
    {
        va->unbindIndexBuffer();
    }
}

// Vertex array --------------------------------------------------------------//

VertexArray* VertexArray::activeOne_ = nullptr;

UniquePtr<VertexArray> VertexArray::create()
{
    if (!GlobalPtr<Window>::valid())
        return nullUniquePtr<VertexArray>();
    try
    {
        switch(Window::instance()->context()->type())
        {
            case (GraphicsContext::Type::OpenGL) :
                return makeUnique<OpenGLVertexArray>();
        }
    }
    catch(...){}
    return nullUniquePtr<VertexArray>();
}

// Uniform Buffer Object -----------------------------------------------------//

UniquePtr<UniformBuffer> UniformBuffer::create(uint32_t size)
{
    if (!GlobalPtr<Window>::valid())
        return nullUniquePtr<UniformBuffer>();
    try
    {
        switch(Window::instance()->context()->type())
        {
            case (GraphicsContext::Type::OpenGL) :
                return makeUnique<OpenGLUniformBuffer>(size);
        }
    }
    catch(...){}
    return nullUniquePtr<UniformBuffer>();
}

// Uniform Buffer Object  2 --------------------------------------------------//

DynamicUniformBuffer::DynamicUniformBuffer
(
    uint32_t maxSize, 
    const std::string& name
) :
id_(0), 
size_(0), 
maxSize_(maxSize), 
bindingPoint_(-1), 
name_(name)
{
    rawBuffer_ = new unsigned char[maxSize];
};

UniquePtr<DynamicUniformBuffer> DynamicUniformBuffer::create
(
    uint32_t size, 
    const std::string& name
)
{
    if (!GlobalPtr<Window>::valid())
        return nullUniquePtr<DynamicUniformBuffer>();
    try
    {
        switch(Window::instance()->context()->type())
        {
            case (GraphicsContext::Type::OpenGL) :
                return makeUnique<OpenGLDynamicUniformBuffer>(size, name);
                break;
        }
    }
    catch(...){}
    return nullUniquePtr<DynamicUniformBuffer>();
}

DynamicUniformBuffer::~DynamicUniformBuffer()
{
    if (rawBuffer_ != nullptr)
        delete[] rawBuffer_;
    // Also remove this dynamic uniform buffers from the clientBuffers_
    // array of all uniforms registered with this buffer
    auto weakThis = weakFromThis();
    for (unsigned int i=0; i<uniformWrappers_.size(); i++)
    {
        auto u = uniformWrappers_[i]->uniform;
        if (u.valid())
        {
            auto it = std::find_if
            (
                u->clientBuffers_.begin(),
                u->clientBuffers_.end(),
                [&weakThis](auto& dub){return dub == weakThis;}
            );
            if (it != u->clientBuffers_.end())
                u->clientBuffers_.erase(it);
        }
        delete uniformWrappers_[i];
    }
    uniformWrappers_.resize(0);
}

uint32_t DynamicUniformBuffer::sizeOf(const Uniform* uniform) const
{
    return 
        uniform == nullptr ?
        0.0 :
        uniform->isValueArray() ? 
        arrayElementSizeOf(uniform) * uniform->valueArraySize() :
        typeSizeOf(uniform);
}

bool DynamicUniformBuffer::addUniform(WeakPtr<Uniform> uniform)
{
    // Whether it fits or not is up to recalculateUniformSizesAndOffsets.
    // Uniforms with no data (i.e., samplers, images) are added as well, as
    // they take no space, and their type might change to one with data
    if
    (
        !uniform.valid() ||
        uniformWrappersMap_.find(uniform.get()) != uniformWrappersMap_.end()
    )
        return false;
    auto uw = new UniformWrapper{uniform};
    if (!uniformWrappers_.empty()) // Set previous/next
    {
        uw->previous = uniformWrappers_.back();
        uniformWrappers_.back()->next = uw;
    }
    // Unnamed uniforms too, as they are declared under a placeholder name
    // (see shaderSource)
    uw->markedForSubmission = true;
    nUniformsMarkedForSubmission_++;
    if (uniform->isValueArray())
    {
        uw->arraySubmissionIndexStart = 0u;
        uw->arraySubmissionIndexEnd = uniform->valueArraySize()-1;
    }   
    uniformWrappers_.emplace_back(uw);
    uniformWrappersMap_.insert({uniform.get(), uw});
    recalculateUniformSizesAndOffsets();
    // Add this dynamic buffer to uniform's clientBuffers_. No need to check
    // for its existence in uw->uniform->clientBuffers_ beforehand because
    // a uniform cannot be added to the same buffer twice as it is prevented by
    // the first check over uniformWrappersMap_
    uw->uniform->clientBuffers_.emplace_back(weakFromThis());
    return true;
}

bool DynamicUniformBuffer::removeUniform(WeakPtr<Uniform> uniform)
{
    auto it = std::find_if
    (
        uniformWrappers_.begin(),
        uniformWrappers_.end(),
        [&uniform](const DynamicUniformBuffer::UniformWrapper* uw)
        {
            return uw->uniform==uniform;
        }
    );
    if (it == uniformWrappers_.end()) // Not found
        return false;
    auto uw = *it;
    if (uw->markedForSubmission)
        nUniformsMarkedForSubmission_--;
    if (uw->next != nullptr)
        uw->next->previous = uw->previous;
    if (uw->previous != nullptr)
        uw->previous->next = uw->next;
    uniformWrappers_.erase(it);
    uniformWrappersMap_.erase(uniform.getRaw());
    delete uw;
    recalculateUniformSizesAndOffsets();
    if (!uniform.valid())
        return true;
    auto thisWeakPtr = weakFromThis();
    auto itb = std::find_if
    (
        uniform->clientBuffers_.begin(), 
        uniform->clientBuffers_.end(), 
        [&thisWeakPtr](const WeakPtr<DynamicUniformBuffer>& dub)
        {
            return thisWeakPtr == dub;
        }
    );
    if (itb != uniform->clientBuffers_.end()) // Found
        uniform->clientBuffers_.erase(itb);
    return true;
}

void DynamicUniformBuffer::recalculateUniformSizesAndOffsets()
{
    uint32_t offset = 0;
    // First uniform on which changes in alignment, offsets begin
    UniformWrapper* uw0 = nullptr;
    for (auto* uw : uniformWrappers_)
    {
        // Uniforms that do not fit within maxSize_ take no space, so that the
        // data never exceeds the size of rawBuffer_ (and of the buffer in
        // GPU memory), and neither do expired uniforms (i.e., destroyed, but
        // not yet removed from this buffer)
        const Uniform* uniform = uw->uniform.get();
        uint32_t uniformOffset = offset;
        uint32_t size = 0u;
        uint32_t typeSize = 0u;
        uint32_t arrayElementSize = 0u;
        bool fits = false;
        if (uniform != nullptr)
        {
            auto alignment = alignmentOf(uniform);
            if (uniformOffset % alignment > 0)
                uniformOffset += alignment - (uniformOffset % alignment);
            size = sizeOf(uniform);
            fits = uniformOffset + size <= maxSize_;
        }
        if (fits)
        {
            typeSize = typeSizeOf(uniform);
            if (uniform->isValueArray())
                arrayElementSize = arrayElementSizeOf(uniform);
        }
        else
        {
            uniformOffset = offset;
            size = 0u;
        }
        if
        (
            uw0 == nullptr &&
            (
                uw->offset != uniformOffset ||
                uw->size != size ||
                uw->typeSize != typeSize ||
                uw->arrayElementSize != arrayElementSize
            )
        )
            uw0 = uw;
        uw->offset = uniformOffset;
        uw->size = size;
        uw->typeSize = typeSize;
        uw->arrayElementSize = arrayElementSize;
        uw->fits = fits;
        offset = uniformOffset + size;
    }
    size_ = offset;

    // Reupload the data of all uniforms subsequent to uw0
    while (uw0 != nullptr)
    {
        if (uw0->uniform.valid())
            markUniformForSubmission(uw0->uniform.get());
        uw0 = uw0->next;
    }
    submitUniforms();
}

bool DynamicUniformBuffer::fits(const Uniform* uniform) const
{
    auto it = uniformWrappersMap_.find(uniform);
    return it != uniformWrappersMap_.end() && it->second->fits;
}

bool DynamicUniformBuffer::markUniformForSubmission
(
    const Uniform* uniform,
    uint32_t indexStart,
    uint32_t indexEnd
)
{
    auto it = uniformWrappersMap_.find(uniform);
    if (it == uniformWrappersMap_.end())
        return false;
    auto* uw = it->second;
    bool isArray = uw->uniform.valid() && uniform->isValueArray();
    if (isArray)
    {
        // Elements out of range, if any, are not submitted
        uint32_t indexLast = uniform->valueArraySize()-1u;
        if (indexStart > indexLast)
            return false;
        indexEnd = std::min(std::max(indexEnd, indexStart), indexLast);
    }
    if (uw->markedForSubmission)
    {
        // If already marked, e.g., for another range of the same array, the
        // range is widened to include both, as the latter would otherwise not
        // be submitted
        if (isArray)
        {
            uw->arraySubmissionIndexStart =
                std::min(uw->arraySubmissionIndexStart, indexStart);
            uw->arraySubmissionIndexEnd =
                std::max(uw->arraySubmissionIndexEnd, indexEnd);
        }
        return false;
    }
    nUniformsMarkedForSubmission_++;
    uw->markedForSubmission = true;
    if (isArray)
    {
        uw->arraySubmissionIndexStart = indexStart;
        uw->arraySubmissionIndexEnd = indexEnd;
    }
    return true;
}

bool DynamicUniformBuffer::markUniformForSubmission
(
    const Uniform* uniform
)
{
    return markUniformForSubmission
    (
        uniform, 
        0u, 
        uniform->isValueArray() ? uniform->valueArraySize()-1u : 0u
    );
}

bool DynamicUniformBuffer::markArrayUniformRangeForSubmission
(
    const Uniform* uniform,
    uint32_t arrayIndexStart,
    uint32_t arrayIndexEnd
)
{
    return markUniformForSubmission
    (
        uniform, 
        arrayIndexStart, 
        arrayIndexEnd
    );
}

bool DynamicUniformBuffer::markContiguousUniformsForSubmission
(
    const Uniform* uniform0, 
    const Uniform* uniform1
)
{
    if (uniformWrappers_.empty())
        return false;

    auto it0 = uniformWrappersMap_.find(uniform0);
    auto uw0 = it0 == uniformWrappersMap_.end() ? 
        uniformWrappers_.front() : 
        it0->second;
    auto it1 = uniformWrappersMap_.find(uniform1);
    auto uw1 = it1 == uniformWrappersMap_.end() ? 
        uniformWrappers_.back() : 
        it1->second;

    auto uw = uw0;
    while (uw != uw1->next)
    {
        // Arrays already marked for a partial range are widened to their full
        // range as well
        if (!uw->markedForSubmission)
        {
            nUniformsMarkedForSubmission_++;
            uw->markedForSubmission = true;
        }
        if (uw->uniform.valid() && uw->uniform->isValueArray())
        {
            uw->arraySubmissionIndexStart = 0;
            uw->arraySubmissionIndexEnd = uw->uniform->valueArraySize()-1;
        }
        uw = uw->next;
    }
    return true;
}

void DynamicUniformBuffer::submitUniforms(bool forceSubmitAllUniforms)
{
    bool someUniformsToBeDeleted = false;
    if 
    (
        uniformWrappers_.empty() || 
        (
            !forceSubmitAllUniforms &&
            nUniformsMarkedForSubmission_ == 0u
        )
    )
        return;
    if (nUniformsMarkedForSubmission_ == uniformWrappers_.size())
        forceSubmitAllUniforms = true;
    if (forceSubmitAllUniforms) // Simple case first
    {
        for (auto& uw : uniformWrappers_)
        {
            if (!uw->uniform.valid())
            {
                uw->markedForDeletion = true;
                someUniformsToBeDeleted = true;
                continue;
            }
            // No data, e.g., a sampler, whose native value might also be null
            if (uw->size == 0)
            {
                uw->markedForSubmission = false;
                continue;
            }
            if (uw->uniform->isValueArray())
            {
                const unsigned char* src;
                if (uw->uniform->type() != Uniform::Type::Bool)
                    src = reinterpret_cast<const unsigned char*>
                    (
                        uw->uniform->getNativeValue()
                    );
                else
                {
                    auto boolArray = uw->uniform->getConstValuePtr<bool>();
                    auto intArray = new int[uw->uniform->valueArraySize()];
                    for (unsigned int i=0; i<uw->uniform->valueArraySize(); i++)
                    {
                        intArray[i] = static_cast<int>(boolArray[i]);
                    }
                    src = reinterpret_cast<const unsigned char*>(intArray);
                }
                for (unsigned int i=0; i<uw->uniform->valueArraySize(); i++)
                {
                    std::memcpy
                    (
                        rawBuffer_ + uw->offset + i*uw->arrayElementSize, 
                        src + i*uw->typeSize, 
                        uw->typeSize
                    );
                }
                if (uw->uniform->type() == Uniform::Type::Bool)
                    delete[] src;
            }
            else
            {
                const unsigned char* src = 
                    uw->uniform->type() != Uniform::Type::Bool ?
                    reinterpret_cast<const unsigned char*>
                    (
                        uw->uniform->getNativeValue()
                    ) :
                    reinterpret_cast<const unsigned char*>
                    (
                        new int(uw->uniform->getValue<bool>())
                    );
                std::memcpy
                (
                    rawBuffer_ + uw->offset, 
                    src, 
                    uw->size
                );
                if (uw->uniform->type() == Uniform::Type::Bool)
                    delete src;
            }
            uw->markedForSubmission = false;
        }
        submitData(rawBuffer_, size_, 0u);
        nUniformsMarkedForSubmission_ = 0u;
    }
    else
    {
        // Only update data of uniforms marked for submission. The most
        // efficient way is to chop the data into contiguous blocks of
        // uniforms marked for submission, and upload said blocks in
        // one go each. This is more efficient than submitting every uniform
        // as a separate block
        UniformWrapper* uw = uniformWrappers_[0];
        UniformWrapper* uw0 = nullptr; // Block start
        UniformWrapper* uw1 = nullptr; // Block end
        do
        {
            if (!uw->uniform.valid())
            {
                uw->markedForDeletion = true;
                someUniformsToBeDeleted = true;
                uw = uw->next;
                continue;
            }
            // No data, e.g., a sampler, whose native value might also be null,
            // so not part of any block. Otherwise, it would never be unmarked
            if (uw->markedForSubmission && uw->size == 0)
            {
                uw->markedForSubmission = false;
                nUniformsMarkedForSubmission_--;
            }
            else if
            (
                uw->markedForSubmission &&
                uw->uniform->getNativeValue() != nullptr
            )
            {
                if (uw0 == nullptr)
                    uw0 = uw;
                uw1 = uw;
                uw->markedForSubmission = false;
                nUniformsMarkedForSubmission_--;
            }
            if 
            (
                uw0 != nullptr && 
                uw1 != nullptr &&
                (
                    uw1->next == nullptr || 
                    uw1->next->markedForSubmission == false ||
                    uw1->next->uniform->isValueArray() ||
                    uw0->uniform->isValueArray()
                )
            )
            {
                // If the uniform is an array, treat its range as a separate
                // block altogether for simplicity (it can only be merged with
                // adjacent blocks if the initial or final or whole range are
                // marked for submission, which might not generally be the case)
                if (uw0->uniform->isValueArray())
                    submitArrayUniformRangeNoCheck
                    (
                        uw0, 
                        uw0->arraySubmissionIndexStart,
                        uw0->arraySubmissionIndexEnd
                    );
                else
                {
                    uint32_t blockSize = 
                        uw1->size + uw1->offset - uw0->offset;
                    uw = uw0;
                    while (true)
                    {
                        const unsigned char* src = 
                            uw->uniform->type() != Uniform::Type::Bool ?
                            reinterpret_cast<const unsigned char*>
                            (
                                uw->uniform->getNativeValue()
                            ) :
                            reinterpret_cast<const unsigned char*>
                            (
                                new int(uw->uniform->getValue<bool>())
                            );
                        std::memcpy
                        (
                            rawBuffer_ + uw->offset - uw0->offset, 
                            src, 
                            uw->size
                        );
                        if (uw->uniform->type() == Uniform::Type::Bool)
                            delete src;
                        if (uw == uw1)
                            break;
                        uw = uw->next;
                    };
                    submitData(rawBuffer_, blockSize, uw0->offset);
                }
                uw0 = nullptr;
                uw1 = nullptr;
            }
            uw = uw->next;
        }
        while (uw != nullptr && nUniformsMarkedForSubmission_ > 0);
    }
    if (someUniformsToBeDeleted)
    {
        for (uint32_t i=0; i<uniformWrappers_.size(); i++)
        {
            auto* uw = uniformWrappers_[i];
            if (uw->markedForDeletion)
            {
                removeUniform(uw->uniform);
                i--;
            }
        }
    }
}

bool DynamicUniformBuffer::submitArrayUniformRangeNoCheck
(
    UniformWrapper* uw,
    uint32_t indexStart,
    uint32_t indexEnd
)
{
    indexEnd = std::max(indexStart, indexEnd);
    uint32_t nElements = indexEnd-indexStart+1u;
    uint32_t blockSize = nElements*uw->arrayElementSize;
    if (blockSize == 0)
        return false;
    if (!uw->uniform.valid())
    {
        removeUniform(uw->uniform);
        return false;
    }
    const unsigned char* src;
    if (uw->uniform->type() != Uniform::Type::Bool)
        src = reinterpret_cast<const unsigned char*>
        (
            uw->uniform->getNativeValue()
        ) + indexStart*uw->typeSize;
    else
    {
        auto boolArray = uw->uniform->getConstValuePtr<bool>();
        auto intArray = new int[nElements];
        for (unsigned int i = 0; i < nElements; i++) 
        {
            intArray[i] = static_cast<int>(boolArray[i+indexStart]);
        }
        src = reinterpret_cast<const unsigned char*>(intArray);
    }
    for (unsigned int i=0; i<nElements; i++)
    {
        std::memcpy
        (
            rawBuffer_ + i*uw->arrayElementSize, 
            src + i*uw->typeSize, 
            uw->typeSize
        );
    }
    submitData
    (
        rawBuffer_, 
        blockSize, 
        uw->offset + indexStart*uw->arrayElementSize
    );
    if (uw->uniform->type() == Uniform::Type::Bool)
        delete[] src;
    uw->arraySubmissionIndexStart = 0u;
    uw->arraySubmissionIndexEnd = uw->uniform->valueArraySize()-1u;
    return true;
}

bool DynamicUniformBuffer::submitUniform
(
    const Uniform* uniform,
    uint32_t indexStart,
    uint32_t indexEnd
)
{
    auto it = uniformWrappersMap_.find(uniform);
    if (it == uniformWrappersMap_.end())
        return false;
    auto* uw = it->second;
    if (!uw->uniform.valid())
    {
        removeUniform(uw->uniform);
        return false;
    }
    if (uw->uniform->isValueArray())
        submitArrayUniformRangeNoCheck(uw, indexStart, indexEnd);
    else
    {
        const void* src = 
            uw->uniform->type() != Uniform::Type::Bool ?
            uw->uniform->getNativeValue() :
            static_cast<void*>
            (
                new int(uw->uniform->getValue<bool>())
            );
        submitData
        (
            src,
            uw->size,
            uw->offset
        );
        if (uw->uniform->type() == Uniform::Type::Bool)
            delete static_cast<const bool*>(src);
        if (uw->markedForSubmission)
        {
            uw->markedForSubmission = false;
            nUniformsMarkedForSubmission_--;
        };
    }
    return true;
}

bool DynamicUniformBuffer::submitUniform
(
    const Uniform* uniform
)
{
    return submitUniform
    (
        uniform, 
        0, 
        uniform->isValueArray() ? uniform->valueArraySize()-1u : 0u
    );
}

bool DynamicUniformBuffer::submitArrayUniformRange
(
    const Uniform* uniform,
    uint32_t indexStart,
    uint32_t indexEnd
)
{
    return submitUniform
    (
        uniform, 
        indexStart, 
        indexEnd
    );
}

// Shader Storage Buffer Object ----------------------------------------------//

UniquePtr<ShaderStorageBuffer> ShaderStorageBuffer::create(uint32_t size)
{
    if (!GlobalPtr<Window>::valid())
        return nullUniquePtr<ShaderStorageBuffer>();
    try
    {
        switch(Window::instance()->context()->type())
        {
            case (GraphicsContext::Type::OpenGL) :
                return makeUnique<OpenGLShaderStorageBuffer>(size);
        }
    }
    catch(...){}
    return nullUniquePtr<ShaderStorageBuffer>();
}

}
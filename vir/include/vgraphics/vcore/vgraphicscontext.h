#ifndef V_GRAPHICS_CONTEXT
#define V_GRAPHICS_CONTEXT

#include <cstdint>
#include <iostream>
#include <string>

namespace vir
{

class GraphicsContext
{
public:
    enum class Type
    {
        OpenGL
    };
    // Features and limits of the context that shader sources and shader
    // resource bindings depend on
    struct Capabilities
    {
        // Shader resources can be given their binding points in the shading
        // language source, e.g., via layout(binding=N) in GLSL, as SPIR-V
        // requires. OpenGL >= 4.2
        bool explicitBindings = false;
        // Image load/store, i.e., ImageXX uniforms. OpenGL >= 4.2
        bool images = false;
        // Max number of samplers a fragment shader can use
        uint32_t maxFragmentSamplers = 0;
        // Number of texture units, i.e., of sampler binding points, of a
        // shader program
        uint32_t maxTextureUnits = 0;
        // Max number of images a fragment shader can use (0 if images are not
        // supported)
        uint32_t maxFragmentImages = 0;
        // Number of image units, i.e., of image binding points, of a shader
        // program (0 if images are not supported)
        uint32_t maxImageUnits = 0;
        // Number of uniform buffer binding points
        uint32_t maxUniformBufferBindings = 0;
    };
protected:
    Type type_;
    std::string name_;
    int versionMajor_;
    int versionMinor_;
    std::vector<std::string> supportedExtensions_;
    Capabilities capabilities_;
    GraphicsContext(Type type) : type_(type) {};
public:
    GraphicsContext() = delete;
    virtual ~GraphicsContext() = default;
    const std::string& name() const {return name_;}
    int versionMajor() const {return versionMajor_;}
    int versionMinor() const {return versionMinor_;}
    bool isVersionAtLeast(int major, int minor) const
    {
        return
            versionMajor_ > major ||
            (versionMajor_ == major && versionMinor_ >= minor);
    }
    const Capabilities& capabilities() const {return capabilities_;}
    const std::vector<std::string>& supportedExtensions() const
    {
        return supportedExtensions_;
    }
    bool isExtensionSupported(const std::string& extensionName) const
    {
        return std::find
        (
            supportedExtensions_.begin(),
            supportedExtensions_.end(),
            extensionName
        ) != supportedExtensions_.end();
    }
    Type type() const {return type_;}
    virtual std::vector<std::string> retrieveErrors() const = 0;
};

}

#endif
#include "vpch.h"
#include "vgraphics/vcore/vopengl/vopenglcontext.h"

namespace vir
{

bool OpenGLContext::gladInitialized_ = false;

OpenGLContext::OpenGLContext(void* nativeWindow) : 
GraphicsContext(GraphicsContext::Type::OpenGL)
{
    glfwMakeContextCurrent(static_cast<GLFWwindow*>(nativeWindow));
    if (!gladInitialized_)
    {
        if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
        {
            std::cout << "Failed to initialize GLAD" << std::endl;
            throw std::exception();
        }
        gladInitialized_ = true;
    }
    name_ = reinterpret_cast<const char*>(glGetString(GL_VERSION));
    name_ = "OpenGL "+name_;
    GLint majorVersion, minorVersion;
    glGetIntegerv(GL_MAJOR_VERSION, &majorVersion);
    glGetIntegerv(GL_MINOR_VERSION, &minorVersion);
    versionMajor_ = int(majorVersion);
    versionMinor_ = int(minorVersion);
    GLint nExtensions;
    glGetIntegerv(GL_NUM_EXTENSIONS, &nExtensions);
    supportedExtensions_.resize(nExtensions);
    for (GLint i = 0; i < nExtensions; ++i)
    {
        std::string extension = (const char*)glGetStringi(GL_EXTENSIONS, i);
        supportedExtensions_[i] = extension;
    }
    auto getInteger = [](GLenum name)
    {
        GLint value = 0;
        glGetIntegerv(name, &value);
        return value > 0 ? uint32_t(value) : 0u;
    };
    // Both are core from OpenGL 4.2 (GLSL 4.20). Older contexts could have
    // explicit bindings via GL_ARB_shading_language_420pack, but it would
    // have to be enabled in every shader source, and assigning the bindings
    // once a shader is linked works on those contexts all the same
    capabilities_.explicitBindings = isVersionAtLeast(4, 2);
    capabilities_.images = isVersionAtLeast(4, 2);
    capabilities_.maxFragmentSamplers = getInteger(GL_MAX_TEXTURE_IMAGE_UNITS);
    capabilities_.maxTextureUnits =
        getInteger(GL_MAX_COMBINED_TEXTURE_IMAGE_UNITS);
    if (capabilities_.images)
    {
        capabilities_.maxFragmentImages =
            getInteger(GL_MAX_FRAGMENT_IMAGE_UNIFORMS);
        capabilities_.maxImageUnits = getInteger(GL_MAX_IMAGE_UNITS);
    }
    capabilities_.maxUniformBufferBindings =
        getInteger(GL_MAX_UNIFORM_BUFFER_BINDINGS);
}

std::vector<std::string> OpenGLContext::retrieveErrors() const
{
    GLenum error;
    std::vector<std::string> errors = {};
    while((error = glGetError()) != GL_NO_ERROR)
    {
        switch (error)
        {
        case GL_INVALID_ENUM:
            errors.emplace_back("GL_INVALID_ENUM");
            break;
        case GL_INVALID_VALUE:
            errors.emplace_back("GL_INVALID_VALUE");
            break;
        case GL_INVALID_OPERATION:
            errors.emplace_back("GL_INVALID_OPERATION");
            break;
        case GL_STACK_UNDERFLOW:
            errors.emplace_back("GL_STACK_UNDERFLOW");
            break;
        case GL_STACK_OVERFLOW:
            errors.emplace_back("GL_STACK_OVERFLOW");
            break;
        case GL_OUT_OF_MEMORY:
            errors.emplace_back("GL_OUT_OF_MEMORY");
            break;
        case GL_INVALID_FRAMEBUFFER_OPERATION:
            errors.emplace_back("GL_INVALID_FRAMEBUFFER_OPERATION");
            break;
        case GL_CONTEXT_LOST:
            errors.emplace_back("GL_CONTEXT_LOST");
            break;
        }
    }
    return errors;
}

}
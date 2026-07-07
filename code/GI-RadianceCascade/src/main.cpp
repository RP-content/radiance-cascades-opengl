#include <filesystem>
#include <fstream>
#include <iostream>
#include <ostream>
#include <GL/glew.h>
#include <GLFW/glfw3.h>

#include "imgui/imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"
#include "imgui/imgui_internal.h"
#include <cstdio>

#include "core/CoreService.h"
#include "core/Logger.h"

#define GL_SILENCE_DEPRECATION
#if defined(IMGUI_IMPL_OPENGL_ES2)
#include <GLES2/gl2.h>
#endif


namespace grc
{
    static void glfw_error_callback(int error, const char* description)
    {
        fprintf(stderr, "GLFW Error %d: %s\n", error, description);
    }

    static const char* glsl_version_setup()
    {
        // Decide GL+GLSL versions
#if defined(IMGUI_IMPL_OPENGL_ES2)
        // GL ES 2.0 + GLSL 100 (WebGL 1.0)
        const char* glsl_version = "#version 100";
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 2);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
        glfwWindowHint(GLFW_CLIENT_API, GLFW_OPENGL_ES_API);
#elif defined(IMGUI_IMPL_OPENGL_ES3)
        // GL ES 3.0 + GLSL 300 es (WebGL 2.0)
        const char* glsl_version = "#version 300 es";
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
        glfwWindowHint(GLFW_CLIENT_API, GLFW_OPENGL_ES_API);
#elif defined(__APPLE__)
        // GL 3.2 + GLSL 150
        const char* glsl_version = "#version 150";
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 2);
        glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE); // 3.2+ only
        glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); // Required on Mac
#else
        // GL 3.0 + GLSL 130
        const char* glsl_version = "#version 130";
        glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
        glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 0);
        //glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);  // 3.2+ only
        //glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);            // 3.0+ only
#endif
        core::Logger::log(core::LogLevel::Info,glfwGetVersionString());
        return glsl_version;
    }

    // Main code
    int run()
    {
        glfwSetErrorCallback(glfw_error_callback);

        if (!glfwInit())
            return -1;


        const char* glsl_version = glsl_version_setup();

        // GLFWmonitor* monitor = glfwGetPrimaryMonitor();
        // const GLFWvidmode* mode = glfwGetVideoMode(monitor);
        //
        // // Alle verfügbaren Modi auflisten
        // int modeCount;
        // const GLFWvidmode* modes = glfwGetVideoModes(monitor, &modeCount);
        // for (int i = 0; i < modeCount; i++) {
        //     printf("%dx%d @ %dHz\n", modes[i].width, modes[i].height, modes[i].refreshRate);
        // }

        // Fenster mit 240Hz erstellen
        // glfwWindowHint(GLFW_RED_BITS,     mode->redBits);
        // glfwWindowHint(GLFW_GREEN_BITS,   mode->greenBits);
        // glfwWindowHint(GLFW_BLUE_BITS,    mode->blueBits);
        glfwWindowHint(GLFW_REFRESH_RATE, 240); // explizit 240Hz anfordern


        // Create window with graphics context
        float main_scale = ImGui_ImplGlfw_GetContentScaleForMonitor(glfwGetPrimaryMonitor()); // Valid on GLFW 3.3+ only
        core::Logger::log(core::LogLevel::Info,std::format("Main Scale: {}", main_scale));
        GLFWwindow* window = glfwCreateWindow((int)(1920 * main_scale), (int)(1080 * main_scale),
                                              "Bachelor Robert Peter - Radiance Cascades", nullptr, nullptr);
        if (window == nullptr)
            return 1;
        glfwMakeContextCurrent(window);
        glfwSwapInterval(1); // Enable vsync

        // Setup Dear ImGui context
        IMGUI_CHECKVERSION();
        ImGui::CreateContext();
        ImGuiIO& io = ImGui::GetIO();
        (void)io;
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard; // Enable Keyboard Controls
        io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad; // Enable Gamepad Controls
        io.ConfigFlags |= ImGuiConfigFlags_DockingEnable; // Enable Docking
        io.ConfigFlags |= ImGuiConfigFlags_ViewportsEnable; // Enable Multi-Viewport / Platform Windows
        //io.ConfigViewportsNoAutoMerge = true;
        //io.ConfigViewportsNoTaskBarIcon = true;

        // Setup Dear ImGui style
        ImGui::StyleColorsDark();
        //ImGui::StyleColorsLight();

        // Setup scaling
        ImGuiStyle& style = ImGui::GetStyle();
        style.ScaleAllSizes(main_scale);
        // Bake a fixed style scale. (until we have a solution for dynamic style scaling, changing this requires resetting Style + calling this again)
        style.FontScaleDpi = main_scale;
        // Set initial font scale. (using io.ConfigDpiScaleFonts=true makes this unnecessary. We leave both here for documentation purpose)
#if GLFW_VERSION_MAJOR >= 3 && GLFW_VERSION_MINOR >= 3
        io.ConfigDpiScaleFonts = true;
        // [Experimental] Automatically overwrite style.FontScaleDpi in Begin() when Monitor DPI changes. This will scale fonts but _NOT_ scale sizes/padding for now.
        io.ConfigDpiScaleViewports = true;
        // [Experimental] Scale Dear ImGui and Platform Windows when Monitor DPI changes.
#endif

        // When viewports are enabled we tweak WindowRounding/WindowBg so platform windows can look identical to regular ones.
        if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
        {
            style.WindowRounding = 0.0f;
            style.Colors[ImGuiCol_WindowBg].w = 1.0f;
        }

        // Setup Platform/Renderer backends
        ImGui_ImplGlfw_InitForOpenGL(window, true);
        ImGui_ImplOpenGL3_Init(glsl_version);

        // Load Fonts
        // - If no fonts are loaded, dear imgui will use the default font. You can also load multiple fonts and use ImGui::PushFont()/PopFont() to select them.
        // - AddFontFromFileTTF() will return the ImFont* so you can store it if you need to select the font among multiple.
        // - If the file cannot be loaded, the function will return a nullptr. Please handle those errors in your application (e.g. use an assertion, or display an error and quit).
        // - Use '#define IMGUI_ENABLE_FREETYPE' in your imconfig file to use Freetype for higher quality font rendering.
        // - Read 'docs/FONTS.md' for more instructions and details. If you like the default font but want it to scale better, consider using the 'ProggyVector' from the same author!
        // - Remember that in C/C++ if you want to include a backslash \ in a string literal you need to write a double backslash \\ !
        // - Our Emscripten build process allows embedding fonts to be accessible at runtime from the "fonts/" folder. See Makefile.emscripten for details.
        //style.FontSizeBase = 20.0f;
        //io.Fonts->AddFontDefault();
        //io.Fonts->AddFontFromFileTTF("c:\\Windows\\Fonts\\segoeui.ttf");
        //io.Fonts->AddFontFromFileTTF("../../misc/fonts/DroidSans.ttf");
        //io.Fonts->AddFontFromFileTTF("../../misc/fonts/Roboto-Medium.ttf");
        //io.Fonts->AddFontFromFileTTF("../../misc/fonts/Cousine-Regular.ttf");
        //ImFont* font = io.Fonts->AddFontFromFileTTF("c:\\Windows\\Fonts\\ArialUni.ttf");
        //IM_ASSERT(font != nullptr);

        // Our state
        if (glewInit() != GLEW_OK)
        {
            return -1;
        }

        const GLubyte* renderer = glGetString(GL_RENDERER); // Name der Grafikkarte
        const GLubyte* version = glGetString(GL_VERSION); // OpenGL Version

        core::Logger::log(core::LogLevel::Info,std::format("Renderer: {}", reinterpret_cast<const char*>(renderer)));
        core::Logger::log(core::LogLevel::Info,std::format("OpenGL Version: {}", reinterpret_cast<const char*>(version)));
        GLint maxTextureSize;
        glGetIntegerv(GL_MAX_TEXTURE_SIZE, &maxTextureSize);
        core::Logger::log(core::LogLevel::Info,std::format("Max Texture size: {}",maxTextureSize));
        GLint max3DTextureSize;
        glGetIntegerv(GL_MAX_3D_TEXTURE_SIZE, &max3DTextureSize);
        core::Logger::log(core::LogLevel::Info,std::format("Max 3DTexture size: {}",max3DTextureSize));
        GLint maxArrayTextureLayers;
        glGetIntegerv(GL_MAX_ARRAY_TEXTURE_LAYERS, &maxArrayTextureLayers);
        core::Logger::log(core::LogLevel::Info,std::format("Max ArrayTexture Layers: {}",maxArrayTextureLayers));
        GLint maxCubeMapSize;
        glGetIntegerv(GL_MAX_CUBE_MAP_TEXTURE_SIZE, &maxCubeMapSize);
        core::Logger::log(core::LogLevel::Info,std::format("Max Cubemap size: {}",maxCubeMapSize));

        using core::CoreService;
        auto cs = &CoreService::Instance();
        cs->Initialize(io);
        auto& clear_color = cs->clear_color;

        // int fboWidth = 1920;
        // int fboHeight = 1080;
        //
        // setupFramebuffer(fboWidth, fboHeight);
        float deltaTime = 0.0f; // Zeit zwischen aktuellem und letztem Frame
        float lastFrameTime = 0.0f; // Zeit des letzten Frames
        float lastFrameEnd = 0.0f;
        float currentFrameTime = 0.0f;

        core::Logger::log(core::LogLevel::Info, "Entering main Loop...");


        // Main loop
        while (!glfwWindowShouldClose(window))
        {
            // --- Frame Cap (vor allem anderen, vor PollEvents) ---
            const auto& rs = cs->uiState.renderSettings;
            if (rs.enableFrameCap && rs.maxFps > 0 && !rs.vsync)
            {
                const double targetFrameTime = 1.0 / rs.maxFps;
                const double sleepThreshold  = 0.001; // letzte 1ms: Spin

                double remaining = targetFrameTime - (glfwGetTime() - lastFrameEnd);
                if (remaining > sleepThreshold)
                    ImGui_ImplGlfw_Sleep(static_cast<int>((remaining - sleepThreshold) * 1000.0));
                while (glfwGetTime() - lastFrameEnd < targetFrameTime) {} // Spin
            }

            currentFrameTime = glfwGetTime();
            deltaTime    = static_cast<float>(currentFrameTime - lastFrameTime);
            lastFrameTime    = currentFrameTime;

            PROFILE_FRAME_START(cs->profiler);

            // Poll and handle events (inputs, window resize, etc.)
            // You can read the io.WantCaptureMouse, io.WantCaptureKeyboard flags to tell if dear imgui wants to use your inputs.
            // - When io.WantCaptureMouse is true, do not dispatch mouse input data to your main application, or clear/overwrite your copy of the mouse data.
            // - When io.WantCaptureKeyboard is true, do not dispatch keyboard input data to your main application, or clear/overwrite your copy of the keyboard data.
            // Generally you may always pass all inputs to dear imgui, and hide them from your application based on those two flags.
            glfwPollEvents();

            // pause on minimized
            if (glfwGetWindowAttrib(window, GLFW_ICONIFIED) != 0)
            {
                ImGui_ImplGlfw_Sleep(10);
                continue;
            }
            {
                PROFILE_CPU_SCOPE(cs->profiler,"Handle Events");
                cs->handleEvents(deltaTime);
            }

            cs->tick(deltaTime);

            // --- 2. ImGui Frame ---
            {
                PROFILE_GPU_SCOPE(cs->profiler,"UI");
                ImGui_ImplOpenGL3_NewFrame();
                ImGui_ImplGlfw_NewFrame();
                ImGui::NewFrame();

                cs->RenderUI(io);


                // --- 3. Finales Rendering ---
                int display_w, display_h;
                glfwGetFramebufferSize(window, &display_w, &display_h);
                glViewport(0, 0, display_w, display_h);
                glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
                glClear(GL_COLOR_BUFFER_BIT);

                ImGui::Render();
                ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
            }
            // Update and Render additional Platform Windows
            // (Platform functions may change the current OpenGL context, so we save/restore it to make it easier to paste this code elsewhere.
            //  For this specific demo app we could also call glfwMakeContextCurrent(window) directly)
            if (io.ConfigFlags & ImGuiConfigFlags_ViewportsEnable)
            {
                GLFWwindow* backup_current_context = glfwGetCurrentContext();
                ImGui::UpdatePlatformWindows();
                ImGui::RenderPlatformWindowsDefault();
                glfwMakeContextCurrent(backup_current_context);
            }

            glfwSwapBuffers(window);
            PROFILE_FRAME_END(cs->profiler);
            cs->m_benchmark.Tick(cs->profiler);
            lastFrameEnd = glfwGetTime();
        }

        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();

        glfwDestroyWindow(window);
        glfwTerminate();

        return 0;
    }
}

int main(int, char**)
{
    grc::run();
}

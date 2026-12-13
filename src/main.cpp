#if __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#else
#include <SDL.h>
#endif
#if defined(WINAPI_FAMILY) && (WINAPI_FAMILY == WINAPI_FAMILY_APP)
#include <windows.h>
int SDL_main(int argc, char* argv[]);
int WINAPI WinMain(HINSTANCE, HINSTANCE, LPSTR, int) {
    return SDL_WinRTRunApp(SDL_main, nullptr);
}
#endif
#include <cmath>
#include <cstdint>

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_GAMECONTROLLER) != 0) return 1;

    SDL_Window* window = SDL_CreateWindow(
        "Jam Roguelite - Arcade Sports",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        1280, 720, SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
    if (!window) { SDL_Quit(); return 1; }

    SDL_Renderer* renderer = SDL_CreateRenderer(
        window, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!renderer) { SDL_DestroyWindow(window); SDL_Quit(); return 1; }
    SDL_RenderSetLogicalSize(renderer, 1280, 720);

    SDL_GameController* controller = nullptr;
    for (int i = 0; i < SDL_NumJoysticks(); ++i) {
        if (SDL_IsGameController(i)) { controller = SDL_GameControllerOpen(i); break; }
    }

    float px = 320.0f, py = 360.0f;
    float bx = 640.0f, by = 360.0f, bvx = 220.0f, bvy = 140.0f;
    bool running = true;
    uint64_t last = SDL_GetPerformanceCounter();
    const double freq = static_cast<double>(SDL_GetPerformanceFrequency());

    while (running) {
        uint64_t now = SDL_GetPerformanceCounter();
        float dt = static_cast<float>((now - last) / freq);
        if (dt > 0.05f) dt = 0.05f;
        last = now;

        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = false;
            if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE) running = false;
        }

        const uint8_t* keys = SDL_GetKeyboardState(nullptr);
        float dx = 0.0f, dy = 0.0f;
        if (keys[SDL_SCANCODE_A] || keys[SDL_SCANCODE_LEFT]) dx -= 1.0f;
        if (keys[SDL_SCANCODE_D] || keys[SDL_SCANCODE_RIGHT]) dx += 1.0f;
        if (keys[SDL_SCANCODE_W] || keys[SDL_SCANCODE_UP]) dy -= 1.0f;
        if (keys[SDL_SCANCODE_S] || keys[SDL_SCANCODE_DOWN]) dy += 1.0f;
        bool turbo = keys[SDL_SCANCODE_LSHIFT] != 0;

        if (controller) {
            float ax = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTX) / 32767.0f;
            float ay = SDL_GameControllerGetAxis(controller, SDL_CONTROLLER_AXIS_LEFTY) / 32767.0f;
            if (std::fabs(ax) > 0.2f) dx = ax;
            if (std::fabs(ay) > 0.2f) dy = ay;
            if (SDL_GameControllerGetButton(controller, SDL_CONTROLLER_BUTTON_RIGHTSHOULDER)) turbo = true;
        }

        float len = std::hypot(dx, dy);
        if (len > 1.0f) { dx /= len; dy /= len; }
        float speed = turbo ? 460.0f : 300.0f;
        px += dx * speed * dt;
        py += dy * speed * dt;
        if (px < 80.0f) px = 80.0f; if (px > 1200.0f) px = 1200.0f;
        if (py < 80.0f) py = 80.0f; if (py > 640.0f) py = 640.0f;

        bx += bvx * dt;
        by += bvy * dt;
        if (bx < 80.0f || bx > 1200.0f) bvx = -bvx;
        if (by < 80.0f || by > 640.0f) bvy = -bvy;

        if (std::hypot(bx - px, by - py) < 32.0f) {
            bvx = (bx - px) * 14.0f;
            bvy = (by - py) * 14.0f;
        }

        SDL_SetRenderDrawColor(renderer, 16, 24, 40, 255);
        SDL_RenderClear(renderer);

        SDL_Rect field{60, 60, 1160, 600};
        SDL_SetRenderDrawColor(renderer, 20, 83, 45, 255);
        SDL_RenderFillRect(renderer, &field);
        SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
        SDL_RenderDrawRect(renderer, &field);
        SDL_RenderDrawLine(renderer, 640, 60, 640, 660);

        SDL_Rect playerRect{static_cast<int>(px - 18), static_cast<int>(py - 18), 36, 36};
        SDL_SetRenderDrawColor(renderer, turbo ? 249 : 56, turbo ? 115 : 189, turbo ? 22 : 248, 255);
        SDL_RenderFillRect(renderer, &playerRect);

        SDL_Rect ballRect{static_cast<int>(bx - 10), static_cast<int>(by - 10), 20, 20};
        SDL_SetRenderDrawColor(renderer, 250, 204, 21, 255);
        SDL_RenderFillRect(renderer, &ballRect);

        SDL_RenderPresent(renderer);
    }

    if (controller) SDL_GameControllerClose(controller);
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}

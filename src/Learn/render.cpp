#include <atomic>
#include <deque>
#include <iostream>
#include <mutex>
#include <thread>
#include <tuple>

#define _USE_MATH_DEFINES // To get M_PI
#include <math.h>

// SDL libs
#define SDL_MAIN_HANDLED // The main function is the one of the application, not SDL2main.
#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>
#include <float.h>

#include "render.h"

/**
* \brief Structure holding attributes for a display.
*/
typedef struct sdlDisplay {
	SDL_Renderer* renderer;
	SDL_Window* screen;
	SDL_Texture* texturePendulum;
	SDL_Texture* textureArrow;
	TTF_Font* font;
}sdlDisplay;

// sdlDisplay instance
static sdlDisplay display;

// Replay of (frame, angle, torque), filled by addFrame and shown by the display thread.
static std::mutex replayMutex;
static std::deque<std::tuple<uint64_t, double, double>> replay;

// Number of replays started, shown by the display.
static uint64_t nbReplays = 0;

// Boolean value for closing the display.
static std::atomic<bool> exitDisplay{ false };

// Boolean value for activating and disabling the new replays.
static std::atomic<bool> toggleDisplay{ true };

/**
* \brief Thread of the display, which the end of the program waits for.
*/
static struct DisplayThread {
	std::thread thread;

	~DisplayThread() {
		if (thread.joinable()) {
			std::cout << std::endl << "Close the pendulum window to exit." << std::endl;
			thread.join();
		}
	}
} displayThread;

bool Render::renderInit() {
	display.screen = NULL;
	display.renderer = NULL;

	// Initialize SDL
	fprintf(stderr, "SDL_Init_Start\n");
	SDL_SetMainReady();
	// Keep Ctrl+C stopping the program: by default SDL turns it into an SDL_QUIT event, which only closes the display.
	SDL_SetHint(SDL_HINT_NO_SIGNAL_HANDLERS, "1");
	if (SDL_Init(SDL_INIT_VIDEO)) {
		fprintf(stderr, "Could not initialize SDL - %s\n", SDL_GetError());
		return false;
	}
	fprintf(stderr, "SDL_Init_End\n");


	// Initialize SDL TTF for text display
	fprintf(stderr, "SDL_TTF_Init_Start\n");
	if (TTF_Init()) {
		printf("TTF initialization failed: %s\n", TTF_GetError());
	}
	fprintf(stderr, "SDL_TTF_Init_End\n");

	// Open Font for text display
	display.font = TTF_OpenFont(PATH_TTF, 20);
	if (!display.font) {
		printf("TTF_OpenFont: %s\n", TTF_GetError());
	}

	// Create window
	display.screen = SDL_CreateWindow("Environment_Display", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
		DISPLAY_W, DISPLAY_H, SDL_WINDOW_SHOWN);
	if (!display.screen) {
		fprintf(stderr, "SDL: could not set video mode - exiting\n");
		return false;
	}
	// Create renderer
	display.renderer = SDL_CreateRenderer(display.screen, -1, SDL_RENDERER_ACCELERATED);
	if (!display.renderer) {
		fprintf(stderr, "SDL: could not create renderer - exiting\n");
		return false;
	}

	// Open pendulum image
	SDL_Surface* surfacePendulum = IMG_Load(PATH_PENDULUM);

	if (!surfacePendulum) {
		fprintf(stderr, "IMG_Load: %s\n", IMG_GetError());
		return false;
	}

	display.texturePendulum = SDL_CreateTextureFromSurface(display.renderer,
		surfacePendulum);
	if (!display.texturePendulum) {
		fprintf(stderr, "SDL: could not create pendulum texture - exiting\n");
		return false;
	}

	// Open arrow image
	SDL_Surface* surfaceArrow = IMG_Load(PATH_ARROW);

	if (!surfaceArrow) {
		fprintf(stderr, "IMG_Load: %s\n", IMG_GetError());
		return false;
	}

	display.textureArrow = SDL_CreateTextureFromSurface(display.renderer,
		surfaceArrow);
	if (!display.textureArrow) {
		fprintf(stderr, "SDL: could not create texture - exiting\n");
		return false;
	}
	return true;
}

void Render::addFrame(uint64_t frame, double angle, double torque) {
	// The display is closed, or the new replays are deactivated.
	if (exitDisplay || !toggleDisplay) {
		return;
	}

	std::lock_guard<std::mutex> lock(replayMutex);

	// The first frame starts the display.
	if (!displayThread.thread.joinable()) {
		displayThread.thread = std::thread(Render::controllerLoop);
	}

	// A frame 0 starts a new replay.
	if (frame == 0) {
		replay.clear();
		nbReplays++;
	}
	replay.push_back(std::make_tuple(frame, angle, torque));
}

void Render::controllerLoop() {

	// Display
	if (!renderInit()) {
		exitDisplay = true;
		return;
	}

	// Prepare objects for replays
	float angleDisplay = (float)M_PI;
	float torqueDisplay = 0.0;
	uint64_t frame = 0;
	uint64_t replayNumber = 0;

	while (!exitDisplay) {

		// Show the next frame of the replay, if any.
		{
			std::lock_guard<std::mutex> lock(replayMutex);
			if (!replay.empty()) {
				angleDisplay = (float)std::get<1>(replay.front());
				torqueDisplay = (float)std::get<2>(replay.front());
				frame = std::get<0>(replay.front());
				replay.pop_front();
			}
			replayNumber = nbReplays;
		}

		int event = Render::renderEnv(&angleDisplay, &torqueDisplay, frame, replayNumber);
		switch (event) {
		case 1:
			std::cout << std::endl << "Display " << ((toggleDisplay) ? "de" : "re") << "activated." << std::endl;
			toggleDisplay = !toggleDisplay;
			break;

		case -1:
			exitDisplay = true;
			break;
		case 0:
		default:
			// Nothing to do
			break;
		}
	}
	Render::renderFinalize();
	printf("\nDisplay closed, the training goes on.\n");
	std::cout.flush();
}

void Render::displayText(const char* text, int posX, int posY) {
	// Color of text
	SDL_Color colorGreen = { 0, 255, 0, 255 };

	SDL_Surface* textSurf = TTF_RenderText_Blended(display.font, text,
		colorGreen);
	SDL_Texture* texture = SDL_CreateTextureFromSurface(display.renderer,
		textSurf);

	int width, height;
	SDL_QueryTexture(texture, NULL, NULL, &width, &height);
	SDL_Rect textRect;

	textRect.x = posX;
	textRect.y = posY;
	textRect.w = width;
	textRect.h = height;
	SDL_RenderCopy(display.renderer, texture, NULL, &textRect);

	/* Free resources */
	SDL_FreeSurface(textSurf);
	SDL_DestroyTexture(texture);
}

int Render::renderEnv(float* state, float* torque, uint64_t frame, uint64_t replay) {
	// Select the color for drawing. It is set to red here.
	SDL_SetRenderDrawColor(display.renderer, 255, 255, 255, 255);
	// Clear the entire screen to our selected color.
	SDL_RenderClear(display.renderer);

	// Position of the pendulum in the window
	SDL_Rect destPendulum = { 225, 250, 49, 234 };
	SDL_Point centerPendulum = { 25, 15 };

	// Convert the angle to degree with the offset to match the python training
	float angle = 180.f - state[0] * 180.f / ((float)M_PI);

	// Display the pendulum
	SDL_RenderCopyEx(display.renderer, display.texturePendulum, NULL, &destPendulum, angle, &centerPendulum, SDL_FLIP_NONE);

	if (fabs(*torque) > 0.0) {
		float scale = std::sqrt(std::fabs(*torque));
		// Position of the pendulum in the window
		const int arrowWidth = (int)(178 * scale);
		const int arrowHeight = (int)(69 * scale);

		SDL_Rect destArrow = { (DISPLAY_W - arrowWidth) / 2,
			(int)(DISPLAY_H / 2 + 14 + scale * 50.0), arrowWidth , arrowHeight };

		// Display arrow
		SDL_RenderCopyEx(display.renderer, display.textureArrow, NULL, &destArrow, 0, NULL, (*torque > 0.0) ? SDL_FLIP_HORIZONTAL : SDL_FLIP_NONE);
	}

	// Print Replay text
	char replayString[100];
	sprintf(replayString, "replay: %04llu", (unsigned long long)replay);
	Render::displayText(replayString, 0, 0);

	// Print FrameNumber text
	char frameNumber[100];
	sprintf(frameNumber, " frame: %4llu", (unsigned long long)frame);
	Render::displayText(frameNumber, 0, 22);

	// Proceed to the actual display
	SDL_RenderPresent(display.renderer);

	// Smoother rendering
	SDL_Delay(25);

	SDL_Event event;
	// Grab next events off the queue.
	if (SDL_PollEvent(&event)) {
		switch (event.type)
		{
		case SDL_KEYDOWN:
			switch (event.key.keysym.sym) {
			case SDLK_t:
				return 1;
			case SDLK_q:
				return -1;
			}
			break; // Prevent fallthrough to SDL_QUIT

		case SDL_QUIT:
			return -1;
		default:
			break;
		}
	}

	return 0;
}

void Render::renderFinalize()
{
	SDL_DestroyTexture(display.texturePendulum);
	SDL_DestroyTexture(display.textureArrow);
	SDL_DestroyRenderer(display.renderer);
	SDL_DestroyWindow(display.screen);
}

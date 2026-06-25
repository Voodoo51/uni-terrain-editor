#include "Window.h"
#include "Input.h"

Window window;

void Window::DeleteContext()
{
 // SDL_GL_DeleteContext(context);
}

//https://thenumb.at/cpp-course/sdl2/08/08.html
void Window::Init(int _SCR_WIDTH, int _SCR_HEIGHT, const char* title)
{
	SCR_WIDTH = _SCR_WIDTH;
	SCR_HEIGHT = _SCR_HEIGHT;

  SDL_InitSubSystem(SDL_INIT_AUDIO);
	SDL_InitSubSystem(SDL_INIT_VIDEO);
	SDL_InitSubSystem(SDL_INIT_EVENTS);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 4);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
	window = SDL_CreateWindow(title, SCR_WIDTH, SCR_HEIGHT, SDL_WINDOW_OPENGL | SDL_WINDOW_RESIZABLE);
	context = SDL_GL_CreateContext(window);
  SDL_SetWindowPosition(window, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
  SDL_SetWindowRelativeMouseMode(window, true);
  SDL_SetWindowMouseGrab(window, true);

  const bool* state = SDL_GetKeyboardState(NULL);
	input.Init(state);

	if (window == NULL)
	{
		std::cout << "Failed to create SDL window" << std::endl;
		atexit(SDL_Quit);
		return;
	}

	if (context == NULL)
	{
		std::cout << "Failed to create SDL context" << std::endl;
		atexit(SDL_Quit);
		return;
	}

  if (!gladLoadGLLoader((GLADloadproc)SDL_GL_GetProcAddress)) {
    printf("Failed to initialize GLAD\n");
    return;
  }
	//SDL_AddEventWatch(resizingEventWatcher, window);
	//SDL_SetRelativeMouseMode(SDL_TRUE);

	SDL_GL_SetSwapInterval(0);
	glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glEnable(GL_DEPTH_TEST);
	glEnable(GL_CULL_FACE);
	//glEnable(GL_FRAMEBUFFER_SRGB);
	glProvokingVertex(GL_FIRST_VERTEX_CONVENTION);

	glCullFace(GL_BACK);
	//glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

	std::cout << "WINDOW INIT DONE!" << std::endl;
	std::cout << std::endl;

}

void Window::PollEvents()
{
	if (!cursorVisible)
	{
	}
	else
	{
	}

	input.scrollY = 0;
  input.SetPreviousKeys();

	while (SDL_PollEvent(&event))
	{
		ImGui_ImplSDL3_ProcessEvent(&event);
		if (event.type == SDL_EVENT_MOUSE_WHEEL)
		{
			if (event.wheel.y > 0) // scroll up
			{
				input.scrollY = 1;
			}
			else if (event.wheel.y < 0) // scroll down
			{
				input.scrollY = -1;
			}
		}

		if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN)
		{
			if (event.button.button == SDL_BUTTON_LEFT)
			{
				input.mouseButtons[0] = true;
				//input.mouseButtons[1] = false;
			}
			else if (event.button.button == SDL_BUTTON_RIGHT)
			{
				//input.mouseButtons[0] = false;
				input.mouseButtons[1] = true;
			}
		}
		else if (event.type == SDL_EVENT_MOUSE_BUTTON_UP)
		{
			if (event.button.button == SDL_BUTTON_LEFT)
			{
			    input.mouseButtons[0] = false;
			    input.mouseButtonProcessed[0] = false;
			}
			else if (event.button.button == SDL_BUTTON_RIGHT)
			{
          input.mouseButtons[1] = false;
			    input.mouseButtonProcessed[1] = false;
			}
		}
    
    /*
 		if (event.type == SDL_EVENT_MOUSE_MOTION)
		{
			SDL_GetMouseState(&input.mouseXPos, &input.mouseYPos);
		}
    */
	 
   /*
		if (event.key.state == SDL_PRESSED)
		{
			input.keys[event.key.keysym.sym] = true;
		}
		else if (event.key.state == SDL_RELEASED)
		{
			input.keys[event.key.keysym.sym] = false;
			input.keysProcessed[event.key.keysym.sym] = false;
		}
    */

		/*
		if (event.type == SDL_MOUSEMOTION)
		{
			SDL_GetMouseState(&input.mouseXPos, &input.mouseYPos);
		}
		*/
	}
 
	SDL_GetMouseState(&input.mouseXPos, &input.mouseYPos);
	SDL_GetRelativeMouseState(&input.mouseX, &input.mouseY);
}

void Window::SwapWindow()
{
	SDL_GL_SwapWindow(window);
}

void Window::SetCursorVisible(bool on)
{
	cursorVisible = on;

	if (on)
	{
		  SDL_SetWindowRelativeMouseMode(window, false);
	}
	else
	{
		  SDL_SetWindowRelativeMouseMode(window, true);
	}
}

void Window::SetCursorPosition(int x, int y)
{
    SDL_WarpMouseInWindow(window, x, y);
}

#include "Timer.h"

Timer timer;

void Timer::Init(int capLimit)
{
	this->capLimit = capLimit;
	current = 0;
	previous = 0;
}

void Timer::Tick()
{
	current = SDL_GetTicks();

	//deltaTime = (current - previous);
	deltaTime = (float)(current - previous);
}


bool Timer::CanUpdate()
{
	if (deltaTime > (1000.0f / capLimit))
	{
		previous = current;
		time += deltaTime;
		return true;
	}
	else
	{
		return false;
	}
}

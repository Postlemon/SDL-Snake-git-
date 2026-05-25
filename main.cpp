#include <iostream>
#include <algorithm>
#include <cmath>
#include <vector>
#include <array>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_ttf/SDL_ttf.h>
#define WIDTH 800
#define HEIGHT 600
#define CELLSIZE 20
using namespace std;
float movementSpeed = 100.0f;
uint32_t OldTime = 0;
uint32_t NewTime = 0;
uint32_t interval = 2000;
uint32_t calctime = 0;
float DeltaTime = 0.0f;
int score = 0;
uint32_t moveTimer = 0;
const uint32_t moveDelay = 50;
struct colors
{
    int r;
    int g;
    int b;
    int a;
};
colors bgColor = {0, 0, 0, 255};
colors bgColorGameOver = {0, 0, 0, 100};
colors textColor = {255, 255, 255, 255};
struct dimensions
{
    float x;
    float y;
    float w;
    float h;
};
class SnakeHead
{
public:
    float x = WIDTH / 2.0f;
    float y = HEIGHT / 2.0f;
    float w = 20.0f;
    float h = 20.0f;
    float getXPosition(SDL_FRect *a)
    {
        return a->x;
    }
    float getYPosition(SDL_FRect *a)
    {
        return a->y;
    }
};
struct windowInit
{
    SDL_Window *pwindow;
    windowInit()
    {
        if (!SDL_Init(SDL_INIT_VIDEO))
        {
            cout << "SDL_Init Error: " << SDL_GetError() << endl;
            SDL_Quit();
        }
        pwindow = SDL_CreateWindow("Snake Game", WIDTH, HEIGHT, SDL_WINDOW_OPENGL);
    }
};

struct textInit
{
    SDL_Window *pwindow;
    textInit()
    {
        if (!TTF_Init())
        {
            cout << "TTF_Init Error: " << SDL_GetError() << endl;
            SDL_Quit();
        }
        pwindow = SDL_CreateWindow("Snake Game", WIDTH, HEIGHT, SDL_WINDOW_OPENGL);
    }
};
struct windowDestroy
{
    SDL_Window *pwindow;
    windowDestroy(SDL_Window *win)
    {
        pwindow = win;
        cout << "Destroying window..." << endl;
        SDL_DestroyWindow(pwindow);
        SDL_Quit();
    }
};
struct renderer
{
    SDL_Renderer *prenderer;
    renderer(SDL_Window *win)
    {
        prenderer = SDL_CreateRenderer(win, nullptr);
    }
};

struct gameoverrenderer
{
    SDL_Renderer *pgrenderer;
    gameoverrenderer(SDL_Window *win)
    {
        pgrenderer = SDL_CreateRenderer(win, nullptr);
    }
};

struct destroyGameOverRenderer
{
    SDL_Renderer *pgrenderer;
    destroyGameOverRenderer(SDL_Renderer *renderer)
    {
        pgrenderer = renderer;
        SDL_DestroyRenderer(pgrenderer);
    }
};
struct destroyRenderer
{
    SDL_Renderer *prenderer;
    destroyRenderer(SDL_Renderer *renderer)
    {
        prenderer = renderer;
        SDL_DestroyRenderer(prenderer);
    }
};
SDL_FRect rectangles(SDL_Renderer *renderer, dimensions dim)
{
    SDL_FRect rect{dim.x, dim.y, dim.w, dim.h};
    return rect;
}
SDL_FRect snakeHead(SDL_Renderer *renderer)
{
    SnakeHead snake;
    SDL_FRect snakeHead = rectangles(renderer, dimensions{snake.x, snake.y, snake.w, snake.h});
    return snakeHead;
}

SDL_FRect foodRect(SDL_Renderer *renderer)
{
    float randX = (SDL_rand(WIDTH / CELLSIZE)) * CELLSIZE;
    float randY = (SDL_rand(HEIGHT / CELLSIZE)) * CELLSIZE;
    SnakeHead snake;
    SDL_FRect foodRect = rectangles(renderer, dimensions{randX, randY, snake.w, snake.h});
    return foodRect;
}

SDL_FRect snakebody(SDL_Renderer *renderer, SDL_FRect *head)
{
    SnakeHead snake;

    SDL_FRect bodyRect = rectangles(
        renderer,
        dimensions{
            head->x,
            head->y,
            snake.w,
            snake.h});

    return bodyRect;
}
void renderBg(SDL_Renderer *renderer)
{
    SDL_SetRenderDrawColor(renderer, bgColor.r, bgColor.g, bgColor.b, bgColor.a);
    SDL_RenderClear(renderer);
}
void renderBgGameOver(SDL_Renderer *renderer)
{
    SDL_SetRenderDrawColor(renderer, bgColorGameOver.r, bgColorGameOver.g, bgColorGameOver.b, bgColorGameOver.a);
    SDL_RenderClear(renderer);
    SDL_RenderPresent(renderer);
}

void render(SDL_Renderer *renderer, SDL_FRect *rect, colors color)
{
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, color.a);
    SDL_RenderFillRect(renderer, rect);
    SDL_RenderRect(renderer, rect);
    // cout<<"food "<<rect->x<<","<<rect->y;
}
float velocityCalc(uint32_t tick)
{
    DeltaTime = (tick - OldTime) / 1000.0f;
    OldTime = tick;
    return DeltaTime;
}
bool rectsIntersect(const SDL_FRect *a, const SDL_FRect *b)
{
    return a->x < b->x + b->w &&
           a->x + a->w > b->x &&
           a->y < b->y + b->h &&
           a->y + a->h > b->y;
}
int foodIterator(const vector<SDL_FRect> &food, const SDL_FRect *snakeHead)
{
    for (int i = 0; i < static_cast<int>(food.size()); i++)
    {
        if (rectsIntersect(&food[i], snakeHead))
        {
            return i;
        }
    }
    return -1;
}
int bodyCollisionIterator(const vector<SDL_FRect> &body, const SDL_FRect *snakeHead)
{
    for (int i = 0; i < static_cast<int>(body.size()); i++)
    {
        if (rectsIntersect(&body[i], snakeHead))
        {
            return i;
        }
    }
    return -1;
}

int HeadWallCollision(const SDL_FRect *snakeHead)
{
    if (snakeHead->x < 0 || snakeHead->x >= WIDTH || snakeHead->y < 0 || snakeHead->y >= HEIGHT)
    {
        return 1;
    }
    return -1;
}
void bodyIterator(vector<SDL_FRect> &body, float headX, float headY, int direction)
{

    float prevX = headX;
    float prevY = headY;

    for (auto &segment : body)
    {
        float tempX = segment.x;
        float tempY = segment.y;

        segment.x = prevX;
        segment.y = prevY;

        prevX = tempX;
        prevY = tempY;
    }
}

int mainGameLoop(windowInit win)
{
    SDL_KeyboardEvent keyEvent;
    bool game = true;
    int direction = 0;
    float speed = 0.0f;
    SDL_Event event;
    renderer renderer(win.pwindow);
    SDL_FRect psnakeHead = snakeHead(renderer.prenderer);
    // SDL_FRect foodSingle = foodRect(renderer.prenderer);
    int foodFound;
    int bodyhit;
    int borderHit;
    float oldHeadX = 0.0f;
    float oldHeadY = 0.0f;
    OldTime = SDL_GetTicks();
    vector<SDL_FRect> food;
    vector<SDL_FRect> body;
    food.push_back(foodRect(renderer.prenderer));

    while (game)
    {
        NewTime = SDL_GetTicks();
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_EVENT_QUIT)
            {
                game = false;
            }
            if (event.type == SDL_EVENT_KEY_DOWN)
            {
                keyEvent = event.key;
                switch (keyEvent.scancode)
                {
                case SDL_SCANCODE_W:
                    if (direction != 0)
                        direction = 1;
                    break;
                case SDL_SCANCODE_S:
                    if (direction != 1)
                        direction = 0;
                    break;
                case SDL_SCANCODE_A:
                    if (direction != 3)
                        direction = 2;
                    break;
                case SDL_SCANCODE_D:
                    if (direction != 2)
                        direction = 3;
                    break;

                default:
                    break;
                }

                if (keyEvent.scancode == SDL_SCANCODE_R)
                {
                    destroyRenderer destroy(renderer.prenderer);
                    return 1;
                }
            }
        }
        renderBg(renderer.prenderer);
        oldHeadX = psnakeHead.x;
        oldHeadY = psnakeHead.y;
        // float delta = velocityCalc(NewTime);
        moveTimer += NewTime - OldTime;
        OldTime = NewTime;
        if (moveTimer >= moveDelay)
        {
            moveTimer = 0;

            float oldHeadX = psnakeHead.x;
            float oldHeadY = psnakeHead.y;
            switch (direction)
            {
            case 0:
                psnakeHead.y += CELLSIZE;
                break;
            case 1:
                psnakeHead.y -= CELLSIZE;
                break;
            case 2:
                psnakeHead.x -= CELLSIZE;
                break;
            case 3:
                psnakeHead.x += CELLSIZE;
                break;
            }
            bodyIterator(body, oldHeadX, oldHeadY, direction);
            bodyhit = bodyCollisionIterator(body, &psnakeHead);
            borderHit = HeadWallCollision(&psnakeHead);

            if (bodyhit != -1 || borderHit != -1)
            {
                cout<<"Game Over! Your score: " << score << endl;
                destroyRenderer destroy(renderer.prenderer);
                return 1;
            }
        }

        if (NewTime > interval)
        {
            food.push_back(foodRect(renderer.prenderer));
            interval += 2000;
        }
        for (auto &f : food)
        {
            render(renderer.prenderer, &f, colors{255, 0, 0, 255});
        }

        foodFound = foodIterator(food, &psnakeHead);

        if (foodFound != -1)
        {
            food.erase(food.begin() + foodFound);
            if (body.empty())
            {
                body.push_back(snakebody(renderer.prenderer, &psnakeHead));
            }
            else
            {
                body.push_back(body.back());
            }
            score += 10;
        }

        render(renderer.prenderer, &psnakeHead, colors{0, 255, 0, 255});

        for (auto &b : body)
        {
            render(renderer.prenderer, &b, colors{0, 0, 255, 255});
        }

        SDL_RenderPresent(renderer.prenderer);
    }
    destroyRenderer destroy(renderer.prenderer);

    return 0;
}


int main(int argsc, char *argsv[])
{
    windowInit win;
    int result = mainGameLoop(win);
    SDL_Event event;
    SDL_KeyboardEvent keyEvent;
    bool waiting = true;
    if (result == 1)
    {
        while (waiting)
        {
            while (SDL_PollEvent(&event))
            {
                if (event.type == SDL_EVENT_QUIT)
                {
                    waiting = false;
                }
                if (event.type == SDL_EVENT_KEY_DOWN)
                {
                    keyEvent = event.key;
                    if (keyEvent.scancode == SDL_SCANCODE_SPACE)
                    {
                        result = mainGameLoop(win);
                    }
                }
                //gameEndLoop(win);
            }
            // result = mainGameLoop(win);
        }
    }
    windowDestroy destroy(win.pwindow);
    return 0;
}
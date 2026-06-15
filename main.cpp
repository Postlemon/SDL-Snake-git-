#include <iostream>
#include <algorithm>
#include <cmath>
#include <vector>
#include <array>
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <string>
#define WIDTH 800
#define HEIGHT 600
#define CELLSIZE 20
using namespace std;
SDL_AudioSpec spec;
Uint8 *buff = nullptr;
Uint32 len = 0;
SDL_AudioSpec gameendspec;
SDL_AudioSpec deviceSpec;
Uint8 *gameendbuff = nullptr;
Uint32 gameendlen = 0;
SDL_AudioDeviceID audioDevice = 0;
SDL_AudioStream *stream = nullptr;
SDL_AudioStream *gameendstream = nullptr;
float movementSpeed = 100.0f;
uint32_t OldTime = 0;
uint32_t NewTime = 0;
uint32_t foodSpawnTimer = 0;
const uint32_t foodSpawnDelay = 2000;
uint32_t interval = 2000;
uint32_t calctime = 0;
float DeltaTime = 0.0f;
int score = 0;
int prevscore = 0;
int cycle = 0;
uint32_t moveTimer = 0;
const uint32_t moveDelay = 75;
struct colors
{
    int r;
    int g;
    int b;
    int a;
};
colors bgColor = {0, 0, 0, 255};
colors bgColorGameOver = {0, 0, 0, 255};
colors textColor = {255, 255, 255, 255};
string winText = "Your Final Score ";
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
        if (!SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO))
        {
            cout << "SDL_Init Error: " << SDL_GetError() << endl;
            SDL_Quit();
        }
        pwindow = SDL_CreateWindow("Snake Game", WIDTH, HEIGHT, SDL_WINDOW_OPENGL);
    }
};
struct soundInit
{
    soundInit()
    {
        if (!SDL_InitSubSystem(SDL_INIT_AUDIO))
        {
            cout << "SDL_Init Error: " << SDL_GetError() << endl;
            SDL_Quit();
        }
    }
};

struct destroysoundInit
{
    destroysoundInit()
    {
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }
};


struct textInit
{
    textInit()
    {
        if (!TTF_Init())
        {
            cout << "TTF_Init Error: " << SDL_GetError() << endl;
            SDL_Quit();
        }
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

SDL_FRect snakeRectangles(SDL_Renderer *renderer, dimensions dim)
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

    SDL_FRect bodyRect = snakeRectangles(
        renderer,
        dimensions{
            head->x,
            head->y,
            snake.w,
            snake.h});

    return bodyRect;
}
windowInit win;
SDL_Renderer *prenderer;
TTF_Font *font = nullptr;
void renderBg(SDL_Renderer *renderer)
{
    SDL_SetRenderDrawColor(renderer, bgColor.r, bgColor.g, bgColor.b, bgColor.a);
    SDL_RenderClear(renderer);
}
void renderText(SDL_Renderer *renderer, string displayText, float plusHeight, float fontSize, string fontFamily, SDL_Color color)
{
    font = TTF_OpenFont(fontFamily.c_str(), fontSize);
    // SDL_Color color = {255, 255, 255, 255};
    // string gameOver = "game over "+to_string(score);

    SDL_Surface *surface = TTF_RenderText_Blended(font, displayText.c_str(), 0, color);

    SDL_Texture *texture = SDL_CreateTextureFromSurface(renderer, surface);

    float textWidth = (float)surface->w;
    float textHeight = (float)surface->h;

    SDL_FRect rect = {WIDTH / 2.0f - textWidth / 2.0f, (HEIGHT / 2.0f - textHeight) + plusHeight / 2.0f, textWidth, textHeight};

    SDL_RenderTexture(renderer, texture, NULL, &rect);

    SDL_DestroySurface(surface);
    SDL_DestroyTexture(texture);
}
void loadAudioAte()
{
    if (!SDL_LoadWAV("./ate.wav", &spec, &buff, &len))
    {
        cout << "WAV Load Error: " << SDL_GetError() << endl;
    }
    else
    {
        cout << "Loaded Audio Spec: " << spec.format << " | " << spec.channels << " ch | " << spec.freq << "Hz" << endl;
        audioDevice = SDL_OpenAudioDevice(SDL_AUDIO_DEVICE_DEFAULT_PLAYBACK, &spec);
        deviceSpec = spec;
        stream = SDL_CreateAudioStream(&spec, &deviceSpec);
        SDL_BindAudioStream(audioDevice, stream);
        SDL_ResumeAudioDevice(audioDevice);
    }
    
}
void loadAudioGameEnd()
{
    if (!SDL_LoadWAV("./hit.wav", &gameendspec, &gameendbuff, &gameendlen))
    {
        cout << "WAV Load Error: " << SDL_GetError() << endl;
    }
    else
    {
        gameendstream = SDL_CreateAudioStream(&gameendspec, &deviceSpec);
        SDL_BindAudioStream(audioDevice, gameendstream);
        SDL_ResumeAudioDevice(audioDevice);
    }
    
}
void playAudio(int type)
{
        SDL_PutAudioStreamData(stream, buff, len);
        SDL_FlushAudioStream(stream);   
}
void playAudioGameEnd()
{ 
        SDL_PutAudioStreamData(gameendstream , gameendbuff, gameendlen);
        SDL_FlushAudioStream(gameendstream);  
}
void renderBgGameOver(SDL_Renderer *renderer)
{
    SDL_SetRenderDrawColor(renderer, bgColorGameOver.r, bgColorGameOver.g, bgColorGameOver.b, bgColorGameOver.a);
    SDL_RenderClear(renderer);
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
    SDL_FRect psnakeHead = snakeHead(prenderer);
    // SDL_FRect foodSingle = foodRect(prenderer);
    int foodFound;
    int bodyhit;
    int borderHit;
    score = 0;
    moveTimer = 0;
    foodSpawnTimer = 0;
    OldTime = SDL_GetTicks();
    bool alive = true;
    float oldHeadX = 0.0f;
    float oldHeadY = 0.0f;
    vector<SDL_FRect> food;
    vector<SDL_FRect> body;
    food.push_back(foodRect(prenderer));
    cout << "snake food size" << food.size();

    while (game){
        NewTime = SDL_GetTicks();
        DeltaTime = NewTime - OldTime;
        while (SDL_PollEvent(&event)){
            if (event.type == SDL_EVENT_QUIT){
                game = false;
                return 0;
            }
            if (event.type == SDL_EVENT_KEY_DOWN){
                keyEvent = event.key;
                switch (keyEvent.scancode){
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
            }
        }
        renderBg(prenderer);
        oldHeadX = psnakeHead.x;
        oldHeadY = psnakeHead.y;
        // float delta = velocityCalc(NewTime);
        moveTimer += NewTime - OldTime;
        foodSpawnTimer += DeltaTime;
        OldTime = NewTime;
        if (moveTimer >= moveDelay){
            moveTimer = 0;

            float oldHeadX = psnakeHead.x;
            float oldHeadY = psnakeHead.y;
            switch (direction){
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

            if (bodyhit != -1 || borderHit != -1){
                // cout<<"Game Over! Your score: " << score << endl;
                playAudioGameEnd();
                prevscore = score;
                score = 0;
                food.clear();
                body.clear();

                // destroyRenderer destroy(prenderer);
                return 1;
            }
        }

        if (foodSpawnTimer >= foodSpawnDelay){
            food.push_back(foodRect(prenderer));
            cout << "rendering";
            interval += 2000;
            foodSpawnTimer = 0;
        }
        for (auto &f : food){
            // cout<<"rendering";
            render(prenderer, &f, colors{255, 0, 0, 255});
        }

        foodFound = foodIterator(food, &psnakeHead);

        if (foodFound != -1){
            playAudio(0);
            food.erase(food.begin() + foodFound);
            if (body.empty())
            {
                body.push_back(snakebody(prenderer, &psnakeHead));
            }
            else
            {
                body.push_back(body.back());
            }
            score += 10;
        }

        render(prenderer, &psnakeHead, colors{0, 255, 0, 255});

        for (auto &b : body){
            render(prenderer, &b, colors{0, 0, 255, 255});
        }

        SDL_RenderPresent(prenderer);
    }

    return 0;
}

int gameEndLoop(windowInit win)
{
    SDL_KeyboardEvent keyEvent;
    SDL_Event eventpaused;
    SDL_Event event;
    SDL_KeyboardEvent keyEvent1;
    int result;
    // SDL_FRect foodSingle = foodRect(prenderer);

    bool pause = true;
    while (pause)
    {
        SDL_SetRenderDrawColor(prenderer, 0, 0, 0, 255);
        SDL_RenderClear(prenderer);
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_EVENT_QUIT)
            {
                pause = false;
                return 0;
            }
            if (event.type == SDL_EVENT_KEY_DOWN)
            {
                keyEvent1 = event.key;
                if (keyEvent1.scancode == SDL_SCANCODE_SPACE)
                {
                    SDL_SetRenderDrawColor(prenderer, 0, 0, 0, 255);
                    SDL_RenderClear(prenderer);
                    result = mainGameLoop(win);
                    if (result == 0)
                    {
                        return 0;
                    }
                }
                if (keyEvent1.scancode == SDL_SCANCODE_ESCAPE)
                {
                    pause = false;
                }
            }
        }
        // renderBgGameOver(prenderer);
        SDL_SetRenderDrawColor(prenderer, 0, 0, 0, 255);
        SDL_RenderClear(prenderer);
        renderText(prenderer, "GAME OVER", 0.0f, 32.0f, "./Game Paused DEMO.otf", {255, 255, 255, 255});
        renderText(prenderer, "Your Final Score - " + to_string(prevscore), 50.0f, 25.0f, "./PixelPurl.ttf", {255, 255, 255, 255});
        renderText(prenderer, "Press space to continue or esc to exit", 100.0f, 16.0f, "./PixelPurl.ttf", {128, 128, 128, 255});
        SDL_RenderPresent(prenderer);
    }

    return 0;
}

int main(int argsc, char *argsv[])
{
    textInit text;
    //soundInit soundInit;
    font = TTF_OpenFont("./PixelPurl.ttf", 32);
    SDL_Event event;
    SDL_KeyboardEvent keyEvent;
    bool waiting = true;
    renderer renderer(win.pwindow);
    prenderer = renderer.prenderer;
    loadAudioAte();
    loadAudioGameEnd();
    if(audioDevice != 0)
    {
        SDL_ResumeAudioDevice(audioDevice);
    }
    int result = mainGameLoop(win);
    if (result == 1)
    {
        SDL_SetRenderDrawColor(prenderer, 0, 0, 0, 255);
        SDL_RenderClear(prenderer);
        gameEndLoop(win); // result = mainGameLoop(win);
    }
    if (result == 0)
    {
        TTF_CloseFont(font);

        SDL_DestroyRenderer(prenderer);
        SDL_DestroyWindow(win.pwindow);

        TTF_Quit();
        SDL_Quit();
        return 0;
    }
    if (stream)
        SDL_DestroyAudioStream(stream);
    if (audioDevice)
        SDL_CloseAudioDevice(audioDevice);
    if (buff)
        SDL_free(buff);
    TTF_CloseFont(font);
    //destroysoundInit destroysoundInit;
    SDL_DestroyRenderer(prenderer);
    SDL_DestroyWindow(win.pwindow);

    TTF_Quit();
    SDL_Quit();
    return 0;
}
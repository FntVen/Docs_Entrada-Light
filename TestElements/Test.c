#include "Lib/HEHelper&Maker.h"
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_init.h>
#include <SDL3/SDL_pixels.h>
#include <SDL3/SDL_rect.h>
#include <SDL3/SDL_render.h>
#include <SDL3/SDL_surface.h>
#include <complex.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#define STB_TRUETYPE_IMPLEMENTATION
#include "Lib/stb_truetype.h"

bool _NewLoad = true;
int WnWidth = 1200;
int WnHeight = 600;
HitBox HitBoxes[100] = {0};
enum BtnFunctions{
    TABSELECT,
    RADIO_MENUENABLE,
    TEXTBOX,
    PADDING
};
typedef struct{
    MousePos XY;//Mouse Position
    HitBox Box;//The bounding box & Function Identifier & Function Parameters of the hovered HitBox
    EventParams MouseFocus;//Mouse focus is a 1 based index based on Parameter_1 of Hitbox so subtract 1 to get te correct index
    int FunctionFocus; //The function of the last focused application | The Function parameter on Hitbox is used here but cant be cant be used because it changes on mouse postion
    bool HoverTrigger;//True if the mouse is hovering a hitbox
    SDL_Cursor *Pointer_Normal;//Normal Mouse State
    SDL_Cursor *Pointer_Text;//Mouse hovering a TextBox and the like
    SDL_Cursor *pointer_Select;//Mouse Hovering a selectable item
}MTraits;
MTraits MouseHandler;
MousePos MouseState;
typedef union{
    int NUMBER;
    char DIGIT;
}SimpleConvert;
stbtt_fontinfo INFO;
typedef struct
{
    char *Word;
    SDL_Texture **Textures;
    unsigned char **PixelData;
    int *TX_YOff;
    int Length;
    Color RGB;
    int *Advances;
    float Size;
    float BasePosX;
    float BasePosY;
    int *W;
    int *H;
    int TotalWidth;
    int TotalHeight;
}WordDATA;
typedef struct{
    void *PreviousNode;
    void *NextNode;
    SDL_FRect HitBox;
    WordDATA *Element;
}LinkedNode;
LinkedNode *LNODE;
int AddToLinkedList(LinkedNode NODE)
{
    LinkedNode *N = malloc((size_t)sizeof(LinkedNode));
    *N = NODE;
    if(LNODE == NULL)
    {
        N->PreviousNode = NULL;
        N->NextNode = NULL;
        LNODE = N;
       return 0; 
    }
    N->NextNode = NULL;
    N->PreviousNode = LNODE;
    LNODE->NextNode = N;
    LNODE = N;
    return 0;
}
int TrueTypeBegin(char *FontPath, int FontLenght)
{
    if(FontLenght == 0)
    {
        return 1;
    }
    char TTFCHeck[3] = {0};
    int CheckCounter = 0;
    bool T = true;
    for(int i =0;i<=FontLenght;i++)
    {
        T = true;
        if(CheckCounter<2)
        {
            TTFCHeck[CheckCounter] = FontPath[i];
            CheckCounter++;
        }
        else
        {
            TTFCHeck[0] = TTFCHeck[1];
            TTFCHeck[1] = TTFCHeck[2];
            TTFCHeck[CheckCounter] = FontPath[i];
        }
        char Check = FontPath[i];
        if(i>=3)
        {

            char TTF[3] = "ttf";
            for(int x=0;x<=2;x++)
            {
                char Compare = TTFCHeck[x];
                if(TTF[x] != TTFCHeck[x])
                {
                    T = false;
                    break;
                }
            }
            if(T){break;}
        }
    }
    if(!T)
    {
        return 1;
    }
    FILE *F = fopen(FontPath,"rb");
    if(!F){return SDL_APP_FAILURE;}
    fseek(F, 0, SEEK_END);//Go to the end of the file
    long SZ = ftell(F);//Get the offset from beggining to current position (the end)
    rewind(F);//Reset the read/write pointer
    unsigned char *Data = malloc((size_t)SZ);//Allocate the offfset, which is the entire file
    fread(Data,1,(size_t)SZ,F);
    fclose(F);//Close since the data loading will be done by a function in the library
    int FontOffSet = stbtt_GetFontOffsetForIndex(Data, 0);
    stbtt_InitFont(&INFO, Data, FontOffSet);
    return 0;
}
void TTF_dynamicTexture(){}
SDL_AppResult TTF_staticTexture(WordDATA *DT)
{
    if(DT->Textures)
    {
       goto RenderStep;
    }
    DT->Textures = malloc((size_t) DT->Length * sizeof(SDL_Texture));
    DT->Advances = malloc((size_t) DT->Length * sizeof(int));
    DT->TX_YOff = malloc((size_t) DT->Length * sizeof(int));
    DT->W = malloc((size_t) DT->Length * sizeof(int));
    DT->H = malloc((size_t) DT->Length * sizeof(int));
    DT->PixelData = malloc((size_t) sizeof(int *) * DT->Length);
    float Scale = stbtt_ScaleForPixelHeight(&INFO, DT->Size);
    for(int Letter=0;Letter< DT->Length;Letter++)
    {
        int W,H,XO,YO;
        unsigned char *GrayScale = stbtt_GetCodepointBitmap(&INFO, Scale, Scale, DT->Word[Letter], &W, &H, &XO, &YO);
        unsigned char *RGB32 = malloc((size_t)sizeof(int)*W*H);
        for(int i =0; i<W*H; i++)
        {
            RGB32[i*4+0] = DT->RGB.R;
            RGB32[i*4+1] = DT->RGB.G;
            RGB32[i*4+2] = DT->RGB.B;
            RGB32[i*4+3] = GrayScale[i];
        }
        SDL_Surface *SF = SDL_CreateSurfaceFrom(W, H, SDL_PIXELFORMAT_RGBA32, RGB32, W*4);
        SDL_Texture *TX = SDL_CreateTextureFromSurface(Render, SF);
        SDL_DestroySurface(SF);
        free(GrayScale);
        int Kerning;
        if(Letter == 0)
        {
            Kerning = 0;
        }
        else
        {           
            Kerning = stbtt_GetCodepointKernAdvance(&INFO, DT->Word[Letter-1], DT->Word[Letter]);
            Kerning = Kerning * Scale;
        }
        int Advance, L_Bearing;
        stbtt_GetCodepointHMetrics(&INFO, DT->Word[Letter], &Advance, &L_Bearing);
        Advance = Advance * Scale;
        L_Bearing = L_Bearing * Scale;
        if(Letter == 0)
        {
            DT->Advances[Letter] = L_Bearing;
            DT->Advances[Letter+1] = DT->Advances[Letter] + Advance;
        }
        else
        {
            DT->Advances[Letter] = DT->Advances[Letter] + L_Bearing + Kerning;
                if(Letter+1 != DT->Length)
                {
                    DT->Advances[Letter+1] = DT->Advances[Letter] + Advance;
                }
        }
        DT->Textures[Letter] = TX;
        DT->PixelData[Letter] = RGB32;
        DT->TX_YOff[Letter] = YO;
        DT->W[Letter] = W;
        DT->H[Letter] = H;
        if(Letter == 0)
        {
            DT->TotalHeight = H;
            DT->TotalWidth = W;
        }
        else
        {
            if(DT->TotalHeight < H)
            {
                DT->TotalHeight = H;
            }
            DT->TotalWidth = DT->TotalWidth + W + Advance;
        }
    }
    LinkedNode N = {
        .HitBox = {
          .x = DT->BasePosX,
          .y = DT->BasePosY + *DT->TX_YOff,
          .w = DT->TotalWidth,
          .h = DT->TotalHeight 
        },
        .Element = DT
    };
    AddToLinkedList(N);
    RenderStep:
    for(int Letter = 0; Letter < DT->Length; Letter++)
    {
        SDL_RenderTexture(Render, DT->Textures[Letter], NULL, &(SDL_FRect){
            .x=DT->BasePosX + DT->Advances[Letter],
            .y=DT->BasePosY + DT->TX_YOff[Letter],
            .w=DT->W[Letter],
            .h=DT->H[Letter]
        });
    }
    return SDL_APP_CONTINUE;
}
SDL_AppResult SDL_AppInit(void **appstate, int argc, char *argv[])
{
    if (!SDL_Init(SDL_INIT_VIDEO))
    {
        SDL_Log("Couldn't initialize SDL: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    if (!SDL_CreateWindowAndRenderer("Luciano Test 2", WnWidth, WnHeight, SDL_WINDOW_RESIZABLE, &window, &Render))
    {
        SDL_Log("Couldn't create window/renderer: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    int Result = TrueTypeBegin("Resources/Roboto-Regular.ttf", 28);
    if(Result != 0)
    {
        return SDL_APP_FAILURE;
    }
    SDL_SetRenderLogicalPresentation(Render, WnWidth, WnHeight, SDL_LOGICAL_PRESENTATION_DISABLED);
    SDL_SetWindowMinimumSize(window, WnWidth, WnHeight);
    return SDL_APP_CONTINUE;
}
WordDATA TextWord = (WordDATA){
    .Word = "Test Sample",
    .Length = 11,
    .BasePosX = 200,
    .BasePosY = 200,
    .Size = 24.0f,
    .RGB = {
        .R = 255,
        .B = 255,
        .G = 255
    }
};
WordDATA SecondWord = (WordDATA){
    .Word = "Example",
    .Length = 7,
    .BasePosX = 200,
    .BasePosY = 400,
    .Size = 12.0f,
    .RGB = {
        .R = 255,
        .B = 55,
        .G = 255
    }
};
bool FPass = true;
SDL_AppResult SDL_AppIterate(void *appstate)
{
    int Result = SDL_APP_CONTINUE;
    SDL_SetRenderDrawColor(Render, 60, 60, 60, 255);
    SDL_RenderClear(Render);
    TTF_staticTexture(&TextWord);
    TTF_staticTexture(&SecondWord);
    SDL_RenderPresent(Render);
    FPass = false;
    return Result;
}
SDL_AppResult SDL_AppEvent(void *appstate, SDL_Event *event)
{
    if(event->type == SDL_EVENT_QUIT)
    {
        return SDL_APP_SUCCESS;
    }
    if(event->type == SDL_EVENT_MOUSE_MOTION)
    {
        MouseState.X = event->motion.x;
        MouseState.Y = event->motion.y; 
        LinkedNode *Node = LNODE;
        while(true)
        {
            if(MouseState.X > Node->HitBox.x && MouseState.X < Node->HitBox.x + Node->HitBox.w)
            {
                if(MouseState.Y > Node->HitBox.y && MouseState.Y < Node->HitBox.y + Node->HitBox.h)
                {
                    if(Node->Element == NULL)
                    {
                        printf("No element assigned to node");
                        break;
                    }
                    for(int i = 0; i < Node->Element->Length; i++)//Since its a test we will assume checking was done to prove its text, now search for the specific letter
                    {
                        if(MouseState.X > Node->Element->BasePosX + Node->Element->Advances[i] && 
                           MouseState.X < Node->Element->BasePosX + Node->Element->Advances[i] + Node->Element->W[i])
                        {
                            if(MouseState.Y > Node->HitBox.y && MouseState.Y < Node->HitBox.y + Node->HitBox.h)
                            {
                                
                                SDL_Rect RECT = {
                                    .x = Node->Element->BasePosX + Node->Element->Advances[i],
                                    .y = Node->Element->BasePosY + Node->Element->TX_YOff[i],
                                    .w = Node->Element->W[i],
                                    .h = Node->Element->H[i]
                                };
                                void *Pixels;
                                int Pitch;
                                SDL_LockTexture(Node->Element->Textures[i], &RECT, &Pixels, &Pitch);
                                unsigned char *CPixels = (unsigned char *)Pixels;
                                unsigned char *PixelData = Node->Element->PixelData[i]; 
                                for(int x = 0; x < Node->Element->W[i] * Node->Element->H[i];x++)
                                {
                                    //printf("%p\n",PixelData);
                                    CPixels[x*4+0] = PixelData[x*4+3];
                                    CPixels[x*4+1] = PixelData[x*4+3];
                                    CPixels[x*4+2] = 255;
                                    CPixels[x*4+3] = 255;
                                }
                                SDL_UnlockTexture(Node->Element->Textures[i]);
                                SDL_Surface *SF = SDL_CreateSurfaceFrom(Node->Element->W[i], Node->Element->H[i], SDL_PIXELFORMAT_RGBA32, CPixels, Node->Element->W[i]*4);
                                SDL_Texture *TX = SDL_CreateTextureFromSurface(Render, SF);
                                Node->Element->Textures[i] = TX;
                                SDL_DestroySurface(SF);
                            }
                        }
                    }
                    break;
                }
            }
            if(Node->PreviousNode == NULL)
            {
                break;
            }
            Node = Node->PreviousNode;
        }
    }
    return SDL_APP_CONTINUE;
}
void SDL_AppQuit(void *appstate, SDL_AppResult result)
{
}

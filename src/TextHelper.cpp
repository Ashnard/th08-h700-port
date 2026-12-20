#include "th_pch.h"

#include "Supervisor.hpp"
#include "TextHelper.hpp"
#include "dxutil.hpp"
#include "i18n.hpp"

#ifdef TH08_MODERN_LINUX
#include <SDL.h>
#include <SDL_ttf.h>
#include <math.h>
#include <string>
extern "C" const char *th08_linux_resolve_japanese_font(void);
#endif

namespace th08
{
DIFFABLE_STATIC(IDirect3DSurface8 *, g_TextBufferSurface)

DIFFABLE_STATIC_ARRAY_ASSIGN(FormatInfo, 7, g_FormatInfoArray) = {
    {D3DFMT_X8R8G8B8, 32, 0x00000000, 0x00FF0000, 0x0000FF00, 0x000000FF},
    {D3DFMT_A8R8G8B8, 32, 0xFF000000, 0x00FF0000, 0x0000FF00, 0x000000FF},
    {D3DFMT_X1R5G5B5, 16, 0x00000000, 0x00007C00, 0x000003E0, 0x0000001F},
    {D3DFMT_R5G6B5, 16, 0x00000000, 0x0000F800, 0x000007E0, 0x0000001F},
    {D3DFMT_A1R5G5B5, 16, 0x00008000, 0x00007C00, 0x000003E0, 0x0000001F},
    {D3DFMT_A4R4G4B4, 16, 0x0000F000, 0x00000F00, 0x000000F0, 0x0000000F},
    {(D3DFORMAT)-1, 0, 0, 0, 0, 0},
};

TextHelper::TextHelper()
{
    this->format = (D3DFORMAT)-1;
    this->width = 0;
    this->height = 0;
    this->hdc = 0;
    this->gdiObj2 = 0;
    this->gdiObj = 0;
    this->buffer = NULL;
}

TextHelper::~TextHelper()
{
    ReleaseBuffer();
}

bool TextHelper::ReleaseBuffer()
{
    if (this->hdc)
    {
        SelectObject(this->hdc, this->gdiObj);
        DeleteDC(this->hdc);
        DeleteObject(this->gdiObj2);
        this->format = (D3DFORMAT)-1;
        this->width = 0;
        this->height = 0;
        this->hdc = 0;
        this->gdiObj2 = 0;
        this->gdiObj = 0;
        this->buffer = NULL;
        return true;
    }
    else
    {
        return false;
    }
}

bool TextHelper::AllocateBufferWithFallback(i32 width, i32 height, D3DFORMAT format)
{
    if (TryAllocateBuffer(width, height, format))
    {
        return true;
    }

    if (format == D3DFMT_A1R5G5B5 || format == D3DFMT_A4R4G4B4)
    {
        return TryAllocateBuffer(width, height, D3DFMT_A8R8G8B8);
    }
    if (format == D3DFMT_R5G6B5)
    {
        return TryAllocateBuffer(width, height, D3DFMT_X8R8G8B8);
    }
    return false;
}

struct THBITMAPINFO
{
    BITMAPINFOHEADER bmiHeader;
    RGBQUAD bmiColors[17];
};

#pragma function(memset)
#pragma var_order(imageWidthInBytes, deviceContext, originalBitmapObj, padding, bitmapInfo, formatInfo, bitmapObj,     \
                  bitmapData)
bool TextHelper::TryAllocateBuffer(i32 width, i32 height, D3DFORMAT format)
{
    HGDIOBJ originalBitmapObj;
    u8 *bitmapData;
    HBITMAP bitmapObj;
    FormatInfo *formatInfo;
    THBITMAPINFO bitmapInfo;
    u32 padding;
    HDC deviceContext;
    i32 imageWidthInBytes;

    ReleaseBuffer();
    memset(&bitmapInfo, 0, sizeof(THBITMAPINFO));
    formatInfo = GetFormatInfo(format);
    if (formatInfo == NULL)
    {
        return false;
    }
    imageWidthInBytes = ((((width * formatInfo->bitCount) / 8) + 3) / 4) * 4;
    bitmapInfo.bmiHeader.biSize = sizeof(THBITMAPINFO);
    bitmapInfo.bmiHeader.biWidth = width;
    bitmapInfo.bmiHeader.biHeight = -(height + 1);
    bitmapInfo.bmiHeader.biPlanes = 1;
    bitmapInfo.bmiHeader.biBitCount = formatInfo->bitCount;
    bitmapInfo.bmiHeader.biSizeImage = height * imageWidthInBytes;
    if (format != D3DFMT_X1R5G5B5 && format != D3DFMT_X8R8G8B8)
    {
        bitmapInfo.bmiHeader.biCompression = 3;
        ((u32 *)bitmapInfo.bmiColors)[0] = formatInfo->redMask;
        ((u32 *)bitmapInfo.bmiColors)[1] = formatInfo->greenMask;
        ((u32 *)bitmapInfo.bmiColors)[2] = formatInfo->blueMask;
        ((u32 *)bitmapInfo.bmiColors)[3] = formatInfo->alphaMask;
    }
    bitmapObj = CreateDIBSection(NULL, (BITMAPINFO *)&bitmapInfo, 0, (void **)&bitmapData, NULL, 0);
    if (bitmapObj == NULL)
    {
        return false;
    }
    memset(bitmapData, 0, bitmapInfo.bmiHeader.biSizeImage);
    deviceContext = CreateCompatibleDC(NULL);
    originalBitmapObj = SelectObject(deviceContext, bitmapObj);
    this->hdc = deviceContext;
    this->gdiObj2 = bitmapObj;
    this->buffer = bitmapData;
    this->imageSizeInBytes = bitmapInfo.bmiHeader.biSizeImage;
    this->gdiObj = originalBitmapObj;
    this->width = width;
    this->height = height;
    this->format = format;
    this->imageWidthInBytes = imageWidthInBytes;
    return true;
}

FormatInfo *TextHelper::GetFormatInfo(D3DFORMAT format)
{
    i32 formatIndex;

    for (formatIndex = 0;
         g_FormatInfoArray[formatIndex].format != -1 && g_FormatInfoArray[formatIndex].format != format;
         formatIndex++)
    {
    }
    if (format == -1)
    {
        return NULL;
    }
    return &g_FormatInfoArray[formatIndex];
}

struct A1R5G5B5
{
    u16 blue : 5;
    u16 green : 5;
    u16 red : 5;
    u16 alpha : 1;
};

#pragma var_order(bufferRegion, byteOffset, regionByteCount, adjustedChannel, bufferCursor, bufferStart)
bool TextHelper::InvertAlpha(i32 unusedX, i32 y, i32 spriteWidth, i32 fontHeight, BOOL useGentleColorFalloff)
{
    i32 regionByteCount;
    u8 *bufferRegion;
    i32 byteOffset;
    A1R5G5B5 *bufferCursor;

    i32 adjustedChannel;

    regionByteCount = spriteWidth * fontHeight * 2;
    bufferRegion = &GetBuffer()[y * spriteWidth * 2];
    switch (this->format)
    {
    case D3DFMT_A8R8G8B8:
        for (byteOffset = 3; byteOffset < regionByteCount; byteOffset += 4)
        {
            bufferRegion[byteOffset] = bufferRegion[byteOffset] ^ 0xff;
        }
        break;
    case D3DFMT_A1R5G5B5:
        for (bufferCursor = (A1R5G5B5 *)bufferRegion, byteOffset = 0;
             byteOffset < regionByteCount;
             byteOffset += 2, bufferCursor += 1)
        {
            bufferCursor->alpha ^= 1;
            if (bufferCursor->alpha)
            {
                if (!useGentleColorFalloff)
                {
                    if (bufferCursor->red >= bufferCursor->blue)
                    {
                        adjustedChannel = bufferCursor->red -
                                          bufferCursor->red * byteOffset * 2 / regionByteCount / 3;
                        bufferCursor->red = adjustedChannel >= 0x20 ? 0x1f : adjustedChannel;

                        adjustedChannel = bufferCursor->green -
                                          bufferCursor->green * byteOffset * 2 / regionByteCount / 3;
                        bufferCursor->green = adjustedChannel >= 0x20 ? 0x1f : adjustedChannel;
                    }
                    else
                    {
                        adjustedChannel = bufferCursor->blue -
                                          bufferCursor->blue * byteOffset / regionByteCount / 2;
                        bufferCursor->blue = adjustedChannel >= 0x20 ? 0x1f : adjustedChannel;

                        adjustedChannel = bufferCursor->green -
                                          bufferCursor->green * byteOffset / regionByteCount / 2;
                        bufferCursor->green = adjustedChannel >= 0x20 ? 0x1f : adjustedChannel;
                    }
                }
                else
                {
                    if (bufferCursor->red >= bufferCursor->blue)
                    {
                        adjustedChannel = bufferCursor->red -
                                          bufferCursor->red * byteOffset / regionByteCount / 4;
                        bufferCursor->red = adjustedChannel >= 0x20 ? 0x1f : adjustedChannel;

                        adjustedChannel = bufferCursor->green -
                                          bufferCursor->green * byteOffset / regionByteCount / 4;
                        bufferCursor->green = adjustedChannel >= 0x20 ? 0x1f : adjustedChannel;
                    }
                    else
                    {
                        adjustedChannel = bufferCursor->blue -
                                          bufferCursor->blue * byteOffset / regionByteCount / 4;
                        bufferCursor->blue = adjustedChannel >= 0x20 ? 0x1f : adjustedChannel;

                        adjustedChannel = bufferCursor->green -
                                          bufferCursor->green * byteOffset / regionByteCount / 4;
                        bufferCursor->green = adjustedChannel >= 0x20 ? 0x1f : adjustedChannel;
                    }
                }
            }
            else
            {
                bufferCursor->red = 0;
                bufferCursor->green = 0;
                bufferCursor->blue = 0;
            }
        }
        break;
    case D3DFMT_A4R4G4B4:
        for (byteOffset = 1; byteOffset < regionByteCount; byteOffset = byteOffset + 2)
        {
            bufferRegion[byteOffset] = bufferRegion[byteOffset] ^ 0xf0;
        }
        break;
    default:
        return false;
    }
    return true;
}

u8 *TextHelper::GetBuffer()
{
    return this->buffer;
}

u32 TextHelper::GetImageWidthInBytes()
{
    return this->imageWidthInBytes;
}

i32 TextHelper::GetHeight()
{
    return this->height;
}

HDC TextHelper::GetHDC()
{
    return this->hdc;
}

i32 TextHelper::GetWidth()
{
    return this->width;
}

D3DFORMAT TextHelper::GetFormat()
{
    return this->format;
}

bool TextHelper::IsAllocated()
{
    return this->gdiObj2 != NULL;
}

#pragma function(memcpy)
#pragma var_order(dstBuf, dstWidthBytes, rectToLock, curHeight, srcWidthBytes, outSurfaceDesc, srcBuf, lockedRect,     \
                  width, height, thisFormat, thisHeight)
bool TextHelper::CopyTextToSurface(IDirect3DSurface8 *outSurface)
{
    D3DLOCKED_RECT lockedRect;
    u8 *srcBuf;
    D3DSURFACE_DESC outSurfaceDesc;
    size_t srcWidthBytes;
    int curHeight;
    RECT rectToLock;
    int dstWidthBytes;
    u8 *dstBuf;

    if (!IsAllocated())
    {
        return false;
    }
    outSurface->GetDesc(&outSurfaceDesc);
    rectToLock.left = 0;
    rectToLock.top = 0;
    rectToLock.right = GetWidth();
    rectToLock.bottom = GetHeight();
    if (outSurface->LockRect(&lockedRect, &rectToLock, 0))
    {
        return false;
    }
    dstWidthBytes = lockedRect.Pitch;
    srcWidthBytes = GetImageWidthInBytes();
    srcBuf = GetBuffer();
    dstBuf = (u8 *)lockedRect.pBits;
    if (outSurfaceDesc.Format == GetFormat())
    {
        for (curHeight = 0; curHeight < GetHeight(); curHeight++)
        {
            memcpy(dstBuf, srcBuf, srcWidthBytes);
            srcBuf += srcWidthBytes;
            dstBuf += dstWidthBytes;
        }
    }
    outSurface->UnlockRect();
    return true;
}

#define TEXT_BUFFER_HEIGHT 64

void TextHelper::CreateTextBuffer()
{
    g_Supervisor.d3dDevice->CreateImageSurface(1024, TEXT_BUFFER_HEIGHT, D3DFMT_A1R5G5B5, &g_TextBufferSurface);
}

void TextHelper::ReleaseTextBuffer()
{
    SAFE_RELEASE(g_TextBufferSurface);
}

#pragma function(strlen)
#pragma var_order(hdc, font, textSurfaceDesc, h, textHelper, hdc, srcRect, destRect, destSurface)
void TextHelper::RenderTextToTextureBold(i32 xPos, i32 yPos, i32 spriteWidth, i32 spriteHeight, i32 fontHeight,
                                         i32 fontWidth, COLORREF textColor, COLORREF outlineType, const char *string,
                                         IDirect3DTexture8 *outTexture)
{
    HGDIOBJ h;
    LPDIRECT3DSURFACE8 destSurface;
    RECT destRect;
    RECT srcRect;
    D3DSURFACE_DESC textSurfaceDesc;
    HFONT font;
    HDC hdc;

    font =
        CreateFontA(fontHeight * 2 - 2, 0, 0, 0, FW_SEMIBOLD, false, false, false, SHIFTJIS_CHARSET, OUT_DEFAULT_PRECIS,
                    CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, FF_ROMAN | FIXED_PITCH, TH_FONT_NAME);
    TextHelper textHelper;
    g_TextBufferSurface->GetDesc(&textSurfaceDesc);
    textHelper.AllocateBufferWithFallback(textSurfaceDesc.Width, textSurfaceDesc.Height, textSurfaceDesc.Format);
    hdc = textHelper.GetHDC();
    h = SelectObject(hdc, font);
    textHelper.InvertAlpha(0, 0, spriteWidth * 2, fontHeight * 2 + 6, FALSE);
    SetBkMode(hdc, TRANSPARENT);

    // Render outline.
    if (outlineType != 0xffffffff)
    {
        SetTextColor(hdc, 0);
        TextOutA(hdc, xPos * 2 + 4, 2, string, strlen(string));
        TextOutA(hdc, xPos * 2, 2, string, strlen(string));
        TextOutA(hdc, xPos * 2 + 2, 0, string, strlen(string));
        TextOutA(hdc, xPos * 2 + 2, 4, string, strlen(string));
    }
    else
    {
        SetTextColor(hdc, 0);
        TextOutA(hdc, xPos * 2 + 3, 2, string, strlen(string));
        TextOutA(hdc, xPos * 2 + 1, 2, string, strlen(string));
        TextOutA(hdc, xPos * 2 + 2, 1, string, strlen(string));
        TextOutA(hdc, xPos * 2 + 2, 3, string, strlen(string));
    }
    // Render main text.
    SetTextColor(hdc, textColor);
    TextOutA(hdc, xPos * 2 + 2, 2, string, strlen(string));

    SelectObject(hdc, h);
    textHelper.InvertAlpha(0, 0, spriteWidth * 2, fontHeight * 2 + 6, outlineType == 0xffffffff);
    textHelper.CopyTextToSurface(g_TextBufferSurface);
    SelectObject(hdc, h);
    DeleteObject(font);
    destRect.left = 0;
    destRect.top = yPos;
    destRect.right = spriteWidth;
    destRect.bottom = yPos + fontWidth;
    srcRect.left = 0;
    srcRect.top = 0;
    srcRect.right = spriteWidth * 2;
    srcRect.bottom = fontHeight * 2;
    if (srcRect.right > 1024)
    {
        srcRect.right = 1024;
    }
    outTexture->GetSurfaceLevel(0, &destSurface);
    D3DXLoadSurfaceFromSurface(destSurface, NULL, &destRect, g_TextBufferSurface, NULL, &srcRect, 4, 0);
    SAFE_RELEASE(destSurface);
    return;
}

#pragma function(strlen)
#pragma var_order(hdc, font, textSurfaceDesc, h, textHelper, hdc, srcRect, destRect, destSurface)
void TextHelper::RenderTextToTexture(i32 xPos, i32 yPos, i32 spriteWidth, i32 spriteHeight, i32 fontHeight,
                                     i32 fontWidth, COLORREF textColor, COLORREF outlineType, const char *string,
                                     IDirect3DTexture8 *outTexture)
{
    HGDIOBJ h;
    LPDIRECT3DSURFACE8 destSurface;
    RECT destRect;
    RECT srcRect;
    D3DSURFACE_DESC textSurfaceDesc;
    HFONT font;
    HDC hdc;

    font = CreateFontA(fontHeight * 2, 0, 0, 0, FW_NORMAL, false, false, false, SHIFTJIS_CHARSET, OUT_DEFAULT_PRECIS,
                       CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY, FF_ROMAN | FIXED_PITCH, TH_FONT_NAME);
    TextHelper textHelper;
    g_TextBufferSurface->GetDesc(&textSurfaceDesc);
    textHelper.AllocateBufferWithFallback(textSurfaceDesc.Width, textSurfaceDesc.Height, textSurfaceDesc.Format);
    hdc = textHelper.GetHDC();
    h = SelectObject(hdc, font);
    textHelper.InvertAlpha(0, 0, textSurfaceDesc.Width, fontHeight * 2 + 6, FALSE);
    SetBkMode(hdc, TRANSPARENT);

    // Render outline.
    if (outlineType != 0xffffffff)
    {
        SetTextColor(hdc, 0);
        TextOutA(hdc, xPos * 2 + 4, 2, string, strlen(string));
        TextOutA(hdc, xPos * 2, 2, string, strlen(string));
        TextOutA(hdc, xPos * 2 + 2, 0, string, strlen(string));
        TextOutA(hdc, xPos * 2 + 2, 4, string, strlen(string));
    }
    else
    {
        SetTextColor(hdc, 0);
        TextOutA(hdc, xPos * 2 + 3, 2, string, strlen(string));
        TextOutA(hdc, xPos * 2 + 1, 2, string, strlen(string));
        TextOutA(hdc, xPos * 2 + 2, 1, string, strlen(string));
        TextOutA(hdc, xPos * 2 + 2, 3, string, strlen(string));
    }
    // Render main text.
    SetTextColor(hdc, textColor);
    TextOutA(hdc, xPos * 2 + 2, 2, string, strlen(string));

    SelectObject(hdc, h);
    textHelper.InvertAlpha(0, 0, textSurfaceDesc.Width, fontHeight * 2 + 6, outlineType == 0xffffffff);
    textHelper.CopyTextToSurface(g_TextBufferSurface);
    SelectObject(hdc, h);
    DeleteObject(font);
    destRect.left = 0;
    destRect.top = yPos;
    destRect.right = spriteWidth;
    destRect.bottom = yPos + fontWidth;
    srcRect.left = 0;
    srcRect.top = 0;
    srcRect.right = spriteWidth * 2;
    srcRect.bottom = fontHeight * 2;
    if (srcRect.right > 1024)
    {
        srcRect.right = 1024;
    }
    outTexture->GetSurfaceLevel(0, &destSurface);
    D3DXLoadSurfaceFromSurface(destSurface, NULL, &destRect, g_TextBufferSurface, NULL, &srcRect, 4, 0);
    SAFE_RELEASE(destSurface);
    return;
}

#ifdef TH08_MODERN_LINUX
namespace
{
bool IsUtf8Text(const char *string)
{
    i32 charByteCounter = 1;
    unsigned char curByte;
    size_t len = strlen(string);
    for (size_t i = 0; i < len; i++)
    {
        curByte = (unsigned char)string[i];
        if (charByteCounter == 1)
        {
            if (curByte >= 0x80)
            {
                while (((curByte <<= 1) & 0x80) != 0)
                {
                    charByteCounter++;
                }
                if (charByteCounter == 1 || charByteCounter > 6)
                {
                    return false;
                }
            }
        }
        else
        {
            if ((curByte & 0xC0) != 0x80)
            {
                return false;
            }
            charByteCounter--;
        }
    }
    return charByteCounter <= 1;
}

TTF_Font *GetEnglishFont()
{
    static TTF_Font *font = NULL;
    static bool tried = false;
    if (tried)
    {
        return font;
    }
    tried = true;
    if (!TTF_WasInit() && TTF_Init() != 0)
    {
        return NULL;
    }
    const char *path = th08_linux_resolve_japanese_font();
    if (path == NULL)
    {
        return NULL;
    }
    font = TTF_OpenFont(path, 26);
    if (font != NULL)
    {
        TTF_SetFontStyle(font, TTF_STYLE_BOLD);
    }
    return font;
}

void InvertEnglishAlpha(SDL_Surface *surface, bool gentle)
{
    if (surface == NULL)
    {
        return;
    }
    const i32 width = surface->w;
    const i32 height = surface->h;
    const i32 doubleArea = width * height * 2;
    if (doubleArea == 0 || SDL_LockSurface(surface) != 0)
    {
        return;
    }
    u8 *pixels = (u8 *)surface->pixels;
    const i32 pitch = surface->pitch;
    for (i32 py = 0; py < height; py++)
    {
        for (i32 px = 0; px < width; px++)
        {
            u8 *p = &pixels[py * pitch + px * 4];
            u8 r = p[0];
            u8 g = p[1];
            u8 b = p[2];
            u8 a = p[3];
            if (a > 0)
            {
                i32 i = (py * width + px) * 2;
                if (!gentle)
                {
                    if (r >= b)
                    {
                        r = (u8)(r - (r * i * 2) / doubleArea / 3);
                        g = (u8)(g - (g * i * 2) / doubleArea / 3);
                    }
                    else
                    {
                        b = (u8)(b - (b * i) / doubleArea / 2);
                        g = (u8)(g - (g * i) / doubleArea / 2);
                    }
                }
                else
                {
                    if (r >= b)
                    {
                        r = (u8)(r - (r * i) / doubleArea / 4);
                        g = (u8)(g - (g * i) / doubleArea / 4);
                    }
                    else
                    {
                        b = (u8)(b - (b * i) / doubleArea / 4);
                        g = (u8)(g - (g * i) / doubleArea / 4);
                    }
                }
                p[0] = r;
                p[1] = g;
                p[2] = b;
                p[3] = a;
            }
            else
            {
                p[0] = 0;
                p[1] = 0;
                p[2] = 0;
                p[3] = 0;
            }
        }
    }
    SDL_UnlockSurface(surface);
}
} // namespace
#endif

bool TextHelper::RenderEnglishTextToTexture(IDirect3DTexture8 *outTexture, i32 xPos, i32 yPos, i32 slotWidth,
                                            i32 slotHeight, i32 fontHeight, i32 fontWidth, COLORREF textColor,
                                            COLORREF outlineType, const char *string, i32 align,
                                            f32 horizontalScale)
{
#ifdef TH08_MODERN_LINUX
    if (outTexture == NULL || slotWidth <= 0 || slotHeight <= 0)
    {
        return false;
    }
    TTF_Font *font = GetEnglishFont();
    if (font == NULL)
    {
        return false;
    }
    if (string == NULL)
    {
        string = "";
    }

    std::string utf8Bang;
    if (!IsUtf8Text(string))
    {
        char *converted = SDL_iconv_string("UTF-8", "CP932", string, strlen(string) + 1);
        if (converted != NULL)
        {
            utf8Bang = converted;
            SDL_free(converted);
        }
        else
        {
            utf8Bang = string;
        }
    }
    else
    {
        utf8Bang = string;
    }
    const char *utf8 = utf8Bang.c_str();

    SDL_Surface *textSurf = NULL;
    if (utf8Bang.size() != 0)
    {
        SDL_Color white = {255, 255, 255, 255};
        textSurf = TTF_RenderUTF8_Blended(font, utf8, white);
        if (textSurf == NULL)
        {
            return false;
        }
    }

    const i32 textWidth = (textSurf != NULL) ? textSurf->w : 0;
    f32 hscale = horizontalScale > 0.0f ? horizontalScale : 1.0f;
    if (textWidth > 0)
    {
        const f32 preferred = (f32)textWidth * hscale * 0.5f + 4.0f;
        if (preferred > (f32)slotWidth)
        {
            hscale = (f32)(slotWidth - 4) * 2.0f / (f32)textWidth;
            if (hscale < 0.05f)
            {
                hscale = 0.05f;
            }
        }
    }
    const f32 finalWidth = (textWidth > 0) ? ((f32)textWidth * hscale * 0.5f + 4.0f) : 0.0f;
    f32 offsetPx = 0.0f;
    if (align == 1)
    {
        offsetPx = ((f32)slotWidth - finalWidth) * 0.5f;
    }
    else if (align == 2)
    {
        offsetPx = (f32)slotWidth - finalWidth;
    }
    if (offsetPx < 0.0f)
    {
        offsetPx = 0.0f;
    }

    const i32 topPad = 4;
    const i32 bottomPad = 8;
    i32 dWidth = (i32)ceilf((f32)slotWidth * 2.0f / hscale);
    if (dWidth < 1)
    {
        dWidth = 1;
    }
    if (dWidth > 2048)
    {
        dWidth = 2048;
    }
    i32 dHeight = (textSurf != NULL ? textSurf->h : 0) + topPad + bottomPad;
    if (dHeight < 16)
    {
        dHeight = 16;
    }
    if (dHeight > 128)
    {
        dHeight = 128;
    }

    SDL_Surface *buffer =
        SDL_CreateRGBSurfaceWithFormat(0, dWidth, dHeight, 32, SDL_PIXELFORMAT_RGBA32);
    if (buffer == NULL)
    {
        if (textSurf != NULL)
        {
            SDL_FreeSurface(textSurf);
        }
        return false;
    }
    SDL_FillRect(buffer, NULL, 0);

    if (textSurf != NULL)
    {
        SDL_SetSurfaceBlendMode(textSurf, SDL_BLENDMODE_BLEND);
        const i32 xBasePx = (i32)lroundf(offsetPx * 2.0f / hscale);
        SDL_Rect dstRect;
        if (outlineType != 0xffffffff)
        {
            static const i32 dx[4] = {4, 0, 2, 2};
            static const i32 dy[4] = {2, 2, 0, 4};
            SDL_SetSurfaceColorMod(textSurf, 0, 0, 0);
            for (i32 i = 0; i < 4; i++)
            {
                dstRect.x = xBasePx + dx[i];
                dstRect.y = topPad + dy[i];
                dstRect.w = textSurf->w;
                dstRect.h = textSurf->h;
                SDL_BlitSurface(textSurf, NULL, buffer, &dstRect);
            }
        }
        else
        {
            static const i32 dx[4] = {3, 1, 2, 2};
            static const i32 dy[4] = {2, 2, 1, 3};
            SDL_SetSurfaceColorMod(textSurf, 0, 0, 0);
            for (i32 i = 0; i < 4; i++)
            {
                dstRect.x = xBasePx + dx[i];
                dstRect.y = topPad + dy[i];
                dstRect.w = textSurf->w;
                dstRect.h = textSurf->h;
                SDL_BlitSurface(textSurf, NULL, buffer, &dstRect);
            }
        }

        u8 r = (u8)(textColor & 0xFF);
        u8 g = (u8)((textColor >> 8) & 0xFF);
        u8 b = (u8)((textColor >> 16) & 0xFF);
        SDL_SetSurfaceColorMod(textSurf, r, g, b);
        dstRect.x = xBasePx + 2;
        dstRect.y = topPad;
        dstRect.w = textSurf->w;
        dstRect.h = textSurf->h;
        SDL_BlitSurface(textSurf, NULL, buffer, &dstRect);
        SDL_FreeSurface(textSurf);
        textSurf = NULL;
    }

    i32 bboxTop = dHeight;
    i32 bboxBottom = -1;
    if (SDL_LockSurface(buffer) == 0)
    {
        u8 *pixels = (u8 *)buffer->pixels;
        i32 pitch = buffer->pitch;
        for (i32 y = 0; y < dHeight; y++)
        {
            u8 *row = pixels + y * pitch;
            for (i32 x = 0; x < dWidth; x++)
            {
                if (row[x * 4 + 3] != 0)
                {
                    if (y < bboxTop)
                    {
                        bboxTop = y;
                    }
                    if (y > bboxBottom)
                    {
                        bboxBottom = y;
                    }
                    break;
                }
            }
        }
        SDL_UnlockSurface(buffer);
    }

    const i32 dstRows = slotHeight;
    i32 srcHeight = dstRows * 2;
    i32 srcY = 0;
    if (bboxBottom >= bboxTop)
    {
        i32 contentHeight = bboxBottom - bboxTop + 1;
        if (contentHeight > srcHeight)
        {
            srcHeight = contentHeight;
        }
        i32 center = (bboxTop + bboxBottom + 1) / 2;
        srcY = center - srcHeight / 2;
    }
    else
    {
        srcY = (dHeight - srcHeight) / 2;
    }
    if (srcHeight > dHeight)
    {
        srcHeight = dHeight;
    }
    if (srcY < 0)
    {
        srcY = 0;
    }
    if (srcY + srcHeight > dHeight)
    {
        srcY = dHeight - srcHeight;
    }
    if (srcY < 0)
    {
        srcY = 0;
    }

    InvertEnglishAlpha(buffer, outlineType == 0xffffffff);

    SDL_Surface *outSurf =
        SDL_CreateRGBSurfaceWithFormat(0, slotWidth, dstRows, 32, SDL_PIXELFORMAT_RGBA32);
    if (outSurf == NULL)
    {
        SDL_FreeSurface(buffer);
        return false;
    }
    SDL_FillRect(outSurf, NULL, 0);
    SDL_Rect srcRect;
    srcRect.x = 0;
    srcRect.y = srcY;
    srcRect.w = dWidth;
    srcRect.h = srcHeight;
    SDL_Rect dstRect;
    dstRect.x = 0;
    dstRect.y = 0;
    dstRect.w = slotWidth;
    dstRect.h = dstRows;
    SDL_SoftStretchLinear(buffer, &srcRect, outSurf, &dstRect);
    SDL_FreeSurface(buffer);

    IDirect3DSurface8 *imageSurface = NULL;
    if (g_Supervisor.d3dDevice->CreateImageSurface((UINT)slotWidth, (UINT)dstRows, D3DFMT_A8R8G8B8,
                                                   &imageSurface) != D3D_OK ||
        imageSurface == NULL)
    {
        SDL_FreeSurface(outSurf);
        return false;
    }
    D3DLOCKED_RECT lockedRect;
    if (imageSurface->LockRect(&lockedRect, NULL, 0) != D3D_OK)
    {
        imageSurface->Release();
        SDL_FreeSurface(outSurf);
        return false;
    }
    for (i32 y = 0; y < dstRows; y++)
    {
        const u8 *src = (const u8 *)outSurf->pixels + y * outSurf->pitch;
        u8 *dst = (u8 *)lockedRect.pBits + y * lockedRect.Pitch;
        for (i32 x = 0; x < slotWidth; x++)
        {
            dst[x * 4 + 0] = src[x * 4 + 2];
            dst[x * 4 + 1] = src[x * 4 + 1];
            dst[x * 4 + 2] = src[x * 4 + 0];
            dst[x * 4 + 3] = src[x * 4 + 3];
        }
    }
    imageSurface->UnlockRect();
    SDL_FreeSurface(outSurf);

    IDirect3DSurface8 *destSurface = NULL;
    outTexture->GetSurfaceLevel(0, &destSurface);
    RECT destRect;
    destRect.left = xPos;
    destRect.top = yPos;
    destRect.right = xPos + slotWidth;
    destRect.bottom = yPos + dstRows;
    RECT sourceRect;
    sourceRect.left = 0;
    sourceRect.top = 0;
    sourceRect.right = slotWidth;
    sourceRect.bottom = dstRows;
    HRESULT hr = D3DXLoadSurfaceFromSurface(destSurface, NULL, &destRect, imageSurface, NULL, &sourceRect,
                                            D3DX_FILTER_NONE, 0);
    if (destSurface != NULL)
    {
        destSurface->Release();
    }
    imageSurface->Release();
    return hr == D3D_OK;
#else
    (void)outTexture;
    (void)xPos;
    (void)yPos;
    (void)slotWidth;
    (void)slotHeight;
    (void)fontHeight;
    (void)fontWidth;
    (void)textColor;
    (void)outlineType;
    (void)string;
    (void)align;
    (void)horizontalScale;
    return false;
#endif
}
}; // namespace th08

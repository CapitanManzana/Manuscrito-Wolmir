#include "texture.h"

#ifdef __EMSCRIPTEN__
#include <SDL2/SDL_image.h>
#else
#include <SDL3/SDL_image.h>
#endif
#include <string>

using namespace std;

SDL_Texture* tryLoadTexture(SDL_Renderer* renderer, const char* filename)
{
	SDL_Texture* texture = IMG_LoadTexture(renderer, filename);

	if (texture == nullptr)
		throw "load image texture: "s + filename;

#ifdef __EMSCRIPTEN__
	SDL_SetTextureScaleMode(texture, SDL_ScaleModeNearest);
#else
	SDL_SetTextureScaleMode(texture, SDL_SCALEMODE_NEAREST);
#endif

	return texture;
}

Texture::Texture(SDL_Renderer* renderer, SDL_Texture* texture, int rows, int columns)
  : renderer(renderer)
  , texture(texture)
  , nrows(rows)
  , ncolumns(columns)
{

#ifdef __EMSCRIPTEN__
	SDL_QueryTexture(texture, nullptr, nullptr, &width, &height);
#else
	width = texture->w;
	height = texture->h;
#endif
	
	frameWidth = width / ncolumns;
	frameHeight = height / nrows;
}

Texture::Texture(SDL_Renderer* renderer, const char* filename, int rows, int columns)
  : Texture(renderer, tryLoadTexture(renderer, filename), rows, columns)
{
}

Texture::~Texture()
{
	SDL_DestroyTexture(texture);
}

Texture::Texture(Texture &&other) noexcept
 : renderer(other.renderer)
 , texture(other.texture)
 , width(other.width)
 , height(other.height)
 , nrows(other.nrows)
 , ncolumns(other.ncolumns)
 , frameWidth(other.frameWidth)
 , frameHeight(other.frameHeight)
{
	other.texture = nullptr;
}

Texture&
Texture::operator=(Texture&& other) noexcept
{
	renderer = other.renderer;
	texture = other.texture;
	width = other.width;
	height = other.height;
	nrows = other.nrows;
	ncolumns = other.ncolumns;
	frameWidth = other.frameWidth;
	frameHeight = other.frameHeight;

	other.texture = nullptr;

	return *this;
}

	void Texture::setTexture(SDL_Surface* surface, int rows, int columns)
{
	if (texture != nullptr) {
		SDL_DestroyTexture(texture);
	}

	texture = SDL_CreateTextureFromSurface(renderer, surface);
	nrows = rows;
	ncolumns = columns;

#ifdef __EMSCRIPTEN__
	SDL_QueryTexture(texture, nullptr, nullptr, &width, &height);
#else
	width = texture->w;
	height = texture->h;
#endif

	frameWidth = width / ncolumns;
	frameHeight = height / nrows;
}

SDL_FRect
Texture::getFrameRect(int row, int col) const
{
	return SDL_FRect{float(col * frameWidth), float(row * frameHeight),
	                 float(frameWidth), float(frameHeight)};
}

void
Texture::render() const
{
#ifdef __EMSCRIPTEN__
	SDL_RenderCopyF(renderer, texture, nullptr, nullptr);
#else
	SDL_RenderTexture(renderer, texture, nullptr, nullptr);
#endif
}

void
Texture::render(const SDL_FRect& rect) const
{
#ifdef __EMSCRIPTEN__
	SDL_RenderCopyF(renderer, texture, nullptr, &rect);
#else
	SDL_RenderTexture(renderer, texture, nullptr, &rect);
#endif
}

void
Texture::renderRect(const SDL_FRect& source) const
{
#ifdef __EMSCRIPTEN__
	SDL_RenderCopyF(renderer, texture, nullptr, &source);
#else
	SDL_RenderTexture(renderer, texture, &source, nullptr);
#endif
}

void
Texture::render(const SDL_FRect& rect, double angle, const SDL_FPoint* center, SDL_FlipMode flip) const
{
#ifdef __EMSCRIPTEN__
	SDL_RenderCopyExF(renderer, texture, nullptr, &rect, angle, center, (SDL_RendererFlip)flip);
#else
	SDL_RenderTextureRotated(renderer, texture, nullptr, &rect, angle, center, flip);
#endif
}

void Texture::renderFrame(const SDL_FRect& rect, int row, int col) const
{
	SDL_FRect originF = getFrameRect(row, col);
#ifdef __EMSCRIPTEN__
	SDL_Rect origin = { (int)originF.x, (int)originF.y, (int)originF.w, (int)originF.h };
	SDL_RenderCopyF(renderer, texture, &origin, &rect);
#else
	SDL_RenderTexture(renderer, texture, &originF, &rect);
#endif
}

void Texture::renderFrame(const SDL_FRect& rect, int row, int col, SDL_FlipMode flip) const
{
	SDL_FRect originF = getFrameRect(row, col);
#ifdef __EMSCRIPTEN__
	SDL_Rect origin = { (int)originF.x, (int)originF.y, (int)originF.w, (int)originF.h };
	SDL_RenderCopyExF(renderer, texture, &origin, &rect, 0, nullptr, (SDL_RendererFlip)flip);
#else
	SDL_RenderTextureRotated(renderer, texture, &originF, &rect, 0, nullptr, flip);
#endif
}

void Texture::renderFrame(const SDL_FRect& rect, int row, int col, double angle, const SDL_FPoint* center, SDL_FlipMode flip) const
{
	SDL_FRect originF = getFrameRect(row, col);
#ifdef __EMSCRIPTEN__
	SDL_Rect origin = { (int)originF.x, (int)originF.y, (int)originF.w, (int)originF.h };
	SDL_RenderCopyExF(renderer, texture, &origin, &rect, angle, center, (SDL_RendererFlip)flip);
#else
	SDL_RenderTextureRotated(renderer, texture, &originF, &rect, angle, center, flip);
#endif
}

void
Texture::render(const SDL_FRect& rect, SDL_Color color) const
{
	// Guarda el color original para reestablecerlo después
	SDL_Color original;
	SDL_GetTextureColorMod(texture, &original.r, &original.g, &original.b);

	SDL_SetTextureColorMod(texture, color.r, color.g, color.b);
	render(rect);
	SDL_SetTextureColorMod(texture, original.r, original.g, original.b);
}

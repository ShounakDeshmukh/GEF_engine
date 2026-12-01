#pragma once

#include <cstdint>
#include <glm/vec2.hpp>
#include <memory>
#include <optional>
#include <string>
#include <vector>
#include <unordered_map>

#include "engine/renderTypes.hpp"

struct SDL_Renderer;
struct SDL_Texture;
struct TTF_Font;

namespace engine {

class Window;
class Scene;
struct Text;

/** A sub-region within a texture. origin is the top-left corner, in pixel
 *  coordinates. */
struct Rect {
    glm::vec2 origin{0.f, 0.f};
    glm::vec2 size{0.f, 0.f};
};

/** Handle to a sprite sheet layout created by Renderer::createSpriteSheet. */
using SpriteSheetId = std::uint32_t;

/** The set of frame rects within a sprite sheet texture. */
struct SpriteSheetLayout {
    std::vector<Rect> frames;

    /** Builds a layout from a uniform grid of frameSize cells, columns wide
     *  and rows tall, starting at offset with spacing between cells.
     *  frameCount truncates the result to fewer than columns * rows frames,
     *  for a sheet whose last row isn't fully filled. */
    static SpriteSheetLayout grid(glm::vec2 frameSize, int columns, int rows = 1,
                                  std::optional<int> frameCount = std::nullopt,
                                  glm::vec2 offset = {0.f, 0.f}, glm::vec2 spacing = {0.f, 0.f});
};

/** Determines how renderer coordinates are presented in the window.
 *  Constant uses native output pixels. Proportional uniformly scales a
 *  1920x1080 logical frame to fit while preserving its aspect ratio. */
enum class ScalingMode { Constant, Proportional };

/** Draws into a Window using SDL's hardware-accelerated renderer. */
class Renderer {
public:
    /** Creates a renderer bound to the given window. */
    explicit Renderer(Window& window);
    ~Renderer();

    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;
    Renderer(Renderer&&) noexcept;
    Renderer& operator=(Renderer&&) noexcept;

    /** Fills the entire frame with color. */
    void clear(Color color);
    /** Draws a filled rectangle at position (top-left corner) with the
     *  given size, in color. */
    void fillRect(glm::vec2 position, glm::vec2 size, Color color);
    /** Loads an image file into a GPU texture and returns its id. Throws
     *  std::runtime_error if the file can't be loaded. */
    TextureId loadTexture(const std::string& path);
    /** Registers a sprite sheet layout for texture and returns its id.
     *  Throws std::out_of_range if texture is not a valid id. */
    SpriteSheetId createSpriteSheet(TextureId texture, SpriteSheetLayout layout);
    /** Draws a texture at position (top-left corner). Stretched to fill
     *  size, or tiled across it if tiled is true. sourceRect, if set,
     *  draws only that sub-region of the texture instead of the whole
     *  thing. flipX mirrors it left to right; SDL can't flip a tiled draw, so
     *  it is ignored when tiled. Throws std::out_of_range if texture is not a
     *  valid id. */
    void drawTexture(TextureId texture, glm::vec2 position, glm::vec2 size, bool tiled = false,
                     std::optional<Rect> sourceRect = std::nullopt, bool flipX = false);
    /** Draws every entity that has a Shape, positioned and scaled by its
     *  Transform. Uses the shape's texture if it has one, otherwise its
     *  color. */
    void drawEntities(const Scene& scene);
    /** World position drawn at the window's top-left corner. Only drawEntities()
     *  applies it, so other draw calls stay in screen space (backgrounds, HUDs). */
    void setCamera(glm::vec2 position) noexcept { camera_ = position; }
    glm::vec2 camera() const noexcept { return camera_; }
    /** Presents the frame to the window. */
    void present();

    /** Loads a Font style at the set size */
    FontId loadFont(const std::string& path, float size);

    /** Draws Text at position (top-left corner), check against cache based on id */
    void drawText(EntityId id, const Text& text, glm::vec2 position);

    /** Size text would have if drawn in font, e.g. to center or right-align it. Throws
     *  std::out_of_range if font is not a valid id. */
    glm::vec2 measureText(FontId font, const std::string& text) const;


    /** Deletes cached texture associated with a Text Entity based on EntityId */
    void deleteCachedText(EntityId id){textCache_.erase(id);}

    /** Deletes cached Text textures, needed when changing scenes */
    void clearTextCache(){textCache_.clear();}

    /** Returns the current rendering scaling mode. */
    ScalingMode scalingMode() const noexcept;

    /** Selects the rendering scaling mode. Throws std::runtime_error if SDL
     *  cannot change the logical presentation. */
    void setScalingMode(ScalingMode mode);

    /** Switches between constant and proportional scaling. Throws
     *  std::runtime_error if SDL cannot change the logical presentation. */
    void toggleScalingMode();

private:
    struct Deleter {
        void operator()(SDL_Renderer*) const noexcept;
    };
    struct TextureDeleter {
        void operator()(SDL_Texture*) const noexcept;
    };
    struct SpriteSheetData {
        TextureId texture;
        std::vector<Rect> frames;
    };
    struct FontDeleter {
        void operator()(TTF_Font*) const noexcept;
    };

    struct TextCacheData {
        FontId font;
        std::string val;
        Color color;
        std::unique_ptr<SDL_Texture, TextureDeleter> texture;
        glm::vec2 size;
    };


    static constexpr int referenceWidth_ = 1920;
    static constexpr int referenceHeight_ = 1080;

    std::unique_ptr<SDL_Renderer, Deleter> renderer_;
    std::vector<std::unique_ptr<SDL_Texture, TextureDeleter>> textures_;
    std::vector<SpriteSheetData> spriteSheets_;
    std::vector<std::unique_ptr<TTF_Font, FontDeleter>> fonts_;

    void rebuildTextCache(EntityId id, const Text& text);
    std::unordered_map<EntityId, TextCacheData> textCache_;

    ScalingMode scalingMode_ = ScalingMode::Constant;
    glm::vec2 camera_{0.f, 0.f};
};

} // namespace engine

#pragma once

#include <string>
#include <vector>
#include <unordered_map>
#include <algorithm>
#include <fstream>
#include <random>

#include "SFML/Graphics/Color.hpp"
#include "SFML/Graphics/Image.hpp"
#include "SFML/System/Exception.hpp"
#include "SFML/Graphics/Font.hpp"
#include "SFML/Graphics/Sprite.hpp"
#include "SFML/Audio/SoundBuffer.hpp"
#include "nlohmann/json.hpp"

#include "../log/Log.h"

#include "assets/files/Texture.h"
#include "assets/files/SoundBuffer.h"

#include "animation/SpriteSheet.h"
#include "terrain/TileMap.h"

#include "defaults/unitblock.hpp"
#include "files/Music.h"
#include "particles/Emitter.h"
#include "SFML/Audio/Music.hpp"
#include "terrain/LayerDefinition.h"

namespace LowEngine {
    /**
     * @brief Asset Manager for LowEngine.
     *
     * Static (singleton) class that manages loading and accessing textures, sounds, fonts, and other assets.
     */
    class Assets {
    public:
        /**
         * @brief Load engine's default assets.
         */
        static void LoadDefaultAssets();

        /**
         * @brief Load texture from file
         * @param path Path to the texture file
         * @return Texture ID
         */
        static size_t LoadTexture(const std::string& path);

        /**
         * @brief Load texture from file with alias
         * @param alias Alias that will be used to access the texture
         * @param path Path to texture file
         * @return Unique ID of loaded texture
         */
        static size_t LoadTexture(const std::string& alias, const std::string& path);

        /**
         * @brief Load texture from file and create animation sheet for it.
         * @param path Path to the texture file
         * @param frameWidth Width of a single frame in pixels
         * @param frameHeight Height of a single frame in pixels
         * @param frameCountX Number of frames in X direction
         * @param frameCountY Number of frames in Y direction
         * @return Unique ID of loaded texture
         */
        static size_t LoadTextureWithSpriteSheet(const std::string& path, size_t frameWidth, size_t frameHeight,
                                                 size_t frameCountX, size_t frameCountY);

        /**
         * @brief Load texture from file with alias and create animation sheet for it.
         * @param alias Alias that will be used to access the texture
         * @param path Path to the texture file
         * @param frameWidth Width of a single frame in pixels
         * @param frameHeight Height of a single frame in pixels
         * @param frameCountX Number of frames in X direction
         * @param frameCountY Number of frames in Y direction
         * @return Unique ID of loaded texture
         */
        static size_t LoadTextureWithSpriteSheet(const std::string& alias, const std::string& path, size_t frameWidth,
                                                 size_t frameHeight, size_t frameCountX, size_t frameCountY);

        /**
         * @brief Unload texture by its ID.
         * @param textureId ID of the texture to unload
         */
        static void UnloadTexture(size_t textureId);

        /**
         * @brief Unload texture by its alias.
         * @param textureAlias Alias of the texture to unload
         */
        static void UnloadTexture(const std::string& textureAlias);

        /**
         * @brief Add animation sheet for texture
         * @param textureId ID of the texture
         * @param frameCountX Number of frames in X direction
         * @param frameCountY Number of frames in Y direction
         */
        static void AddSpriteSheet(size_t textureId, size_t frameCountX, size_t frameCountY);

        /**
         * @brief Add animation sheet for texture with alias
         * @param textureAlias Texture alias
         * @param frameCountX Number of frames in X direction
         * @param frameCountY Number of frames in Y direction
         */
        static void AddSpriteSheet(const std::string& textureAlias, size_t frameCountX, size_t frameCountY);

        static void DeleteSpriteSheet(size_t textureId);

        static void DeleteSpriteSheet(const std::string& textureAlias);

        /**
         * @brief Define Animation Clip for a texture.
         *
         * Texture need to have an animation sheet defined before.
         * @param name Name of the animation clip
         * @param textureId ID of the texture
         * @param firstFrameIndex Index of the first frame in the animation
         * @param frameCount Number of frames in the animation
         * @param frameDuration Duration of a single frame in seconds
         */
        static void AddAnimationClip(const std::string& name, size_t textureId, size_t firstFrameIndex,
                                     size_t frameCount, float frameDuration);

        /**
         * @brief Define Animation Clip for a texture with alias.
         *
         * Texture need to have an animation sheet defined before.
         * @param name Name of the animation clip
         * @param textureAlias Texture alias
         * @param firstFrameIndex Index of the first frame in the animation
         * @param frameCount Number of frames in the animation
         * @param frameDuration Duration of a single frame in seconds
         */
        static void AddAnimationClip(const std::string& name, const std::string& textureAlias, size_t firstFrameIndex,
                                     size_t frameCount, float frameDuration);

        /**
         * @brief Load tile map from file.
         *
         * Supports LDTk format (*.ldtkl). Names of layers in file MUST follow the same naming convention as in LowEngine::Terrain::LayerType enum.
         *
         * Mappings are used to assign texture to layer. Only texture following specified layout are supported.
         * Texture must be a vertical texture atlas with all tiles in a single column. Any additional columns can be used for animated tiles.
         * When loading map, engine will read tile's y coordinate as index that later will be used to find tile on the texture.
         *
         * For animated tiles, Animation Clips with aliases must be defined before loading map.
         * Aliases for Clips must be provided on appropriate indexes of LayerToTextureMapping::AnimationClipNames vector.
         * Multiple clips can be defined for a single tile - in that case particular tile with have Clip assigned randomly.
         * @param path Path to the map file (*.ldtkl)
         * @param definitions Vector for each layer to map texture and Animations Clips.
         * @return Map ID
         */
        static size_t LoadTileMap(const std::string& path, const std::vector<Terrain::LayerDefinition>& definitions);

        /**
         * @brief Load tile map from file with alias.
         *
         * Supports LDTk format (*.ldtkl). Names of layers in file MUST follow the same naming convention as in LowEngine::Terrain::LayerType enum.
         *
         * Mappings are used to assign texture to layer. Only texture following specified layout are supported.
         * Texture must be a vertical texture atlas with all tiles in a single column. Any additional columns can be used for animated tiles.
         * When loading map, engine will read tile's y coordinate as index that later will be used to find tile on the texture.
         *
         * For animated tiles, Animation Clips with aliases must be defined before loading map.
         * Aliases for Clips must be provided on appropriate indexes of LayerToTextureMapping::AnimationClipNames vector.
         * Multiple clips can be defined for a single tile - in that case particular tile with have Clip assigned randomly.
         * @param alias Alias that will be used to access the map
         * @param path Path to the map file (*.ldtkl)
         * @param definitions Vector for each layer to map texture and Animations Clips.
         * @return Map ID
         */
        static size_t LoadTileMap(const std::string& alias, const std::string& path,
                                  const std::vector<Terrain::LayerDefinition>& definitions);

        /**
         * @brief Retrieve a tile map by its ID.
         * @param mapId The unique ID of the tile map to retrieve.
         * @return Reference to the requested `Terrain::TileMap`.
         */
        static Terrain::TileMap& GetTileMap(size_t mapId);

        /**
         * @brief Retrieve a tile map by its alias.
         * @param mapAlias The alias of the tile map to retrieve.
         * @return Reference to the requested `Terrain::TileMap`.
         */
        static Terrain::TileMap& GetTileMap(const std::string& mapAlias);

        /**
         * @brief Retrieve Id of the map by its alias.
         * @param mapAlias Alias of the map.
         * @return Id of the map.
         */
        static size_t GetTileMapId(const std::string& mapAlias);

        /**
         * @brief Retrieve all tile map aliases.
         * @return Vector of strings containing all tile map aliases.
		 */
        static std::vector<std::string> GetTileMapAliases();

        /**
         * @brief Check if a sprite sheet exists for a given texture ID.
         * @param textureId The unique ID of the texture.
         * @return `true` if the sprite sheet exists, `false` otherwise.
		 */
        static bool HasSpriteSheet(size_t textureId);

        /**
         * @brief Check if a sprite sheet exists for a given texture alias.
         * @param textureAlias The alias of the texture.
         * @return `true` if the sprite sheet exists, `false` otherwise.
		 */
        static bool HasSpriteSheet(const std::string& textureAlias);

        /**
         * @brief Retrieve the animation sheet associated with a texture ID.
         * @param textureId The unique ID of the texture.
         * @return Pointer to the `Animation::AnimationSheet` if it exists, otherwise `nullptr`.
         */
        static Animation::SpriteSheet& GetSpriteSheet(size_t textureId);

        /**
         * @brief Retrieve the animation sheet associated with a texture alias.
         * @param textureAlias The alias of the texture.
         * @return Pointer to the `Animation::AnimationSheet` if it exists, otherwise throws an exception.
         */
        static Animation::SpriteSheet& GetSpriteSheet(const std::string& textureAlias);

        /**
         * @brief Check if a texture exists by its alias.
         * @param textureAlias The unique alias of the texture.
         * @return `true` if the texture exists, `false` otherwise.
         */
        static bool TextureExists(const std::string& textureAlias);

        /**
         * @brief Retrieve the default texture.
         * @return Reference to the default `sf::Texture`.
         */
        static Files::Texture& GetDefaultTexture();

        /**
         * @brief Retrieve a texture by its ID.
         * @param textureId The unique ID of the texture to retrieve.
         * @return Reference to the requested `sf::Texture`.
         */
        static Files::Texture& GetTexture(size_t textureId);

        /**
         * @brief Retrieve a texture by its alias.
         * @param textureAlias The alias of the texture to retrieve.
         * @return Reference to the requested `sf::Texture`.
         */
        static Files::Texture& GetTexture(const std::string& textureAlias);

        /**
         * @brief Retrieve the ID of a texture by its alias.
         * @param textureAlias The alias of the texture.
         * @return The unique ID of the requested texture.
         */
        static size_t GetTextureId(const std::string& textureAlias);

        /**
         * @brief Retrieve the alias of a texture by its ID.
         * @param textureId The unique ID of the texture.
         * @return The alias of the requested texture.
         */
        static std::string GetTextureAlias(size_t textureId);

        /**
         * @brief Retrieve all texture aliases.
         * @return Vector of strings containing all texture aliases.
         */
        static std::vector<std::string> GetTextureAliases();

        /**
         * @brief Retrieve the default font.
         * @return Reference to the default font.
         */
        static sf::Font& GetDefaultFont();

        /**
		 * @brief Retrieve all loaded fonts aliases.
		 * @return Vector of strings containing all font aliases.
         */
        static std::vector<std::string> GetFontAliases();

        /**
         * @brief Load sound from file.
         * @param path Path to the sound file
         * @return Unique ID of loaded sound
         */
        static size_t LoadSound(const std::string& path);

        /**
         * @brief Load sound from file.
         * @param alias Alias that will be used to access the sound
         * @param path Path to the sound file
         * @return Unique ID of loaded sound
         */
        static size_t LoadSound(const std::string& alias, const std::string& path);

        /**
         * @brief Unloads a previously loaded sound from memory.
         * @param soundId ID of the sound that should be unloaded.
         */
        static void UnloadSound(size_t soundId);

        /**
         * @brief Unloads a previously loaded sound from memory.
         * @param soundAlias Alias of the sound that should be unloaded.
         */
        static void UnloadSound(const std::string& soundAlias);

        /**
         * @brief Check if a sound exists by its alias.
         * @param soundAlias The unique alias of the texture.
         * @return `true` if the texture exists, `false` otherwise.
         */
        static bool SoundExists(const std::string& soundAlias);

        /**
         * @brief Retrieve the default sound.
         * @return Reference to the default `sf::SoundBuffer`.
         */
        static Files::SoundBuffer& GetDefaultSound();

        /**
         * @brief Retrieve a sound buffer by its ID.
         * @param soundId The unique ID of the sound buffer to retrieve.
         * @return Reference to the requested `sf::SoundBuffer`.
         */
        static Files::SoundBuffer& GetSound(size_t soundId);

        /**
         * @brief Retrieve a sound buffer by its alias.
         * @param alias The alias of the sound buffer to retrieve.
         * @return Reference to the requested `sf::SoundBuffer`.
         */
        static Files::SoundBuffer& GetSound(const std::string& alias);

        /**
         * @brief Retrieve the ID of a sound by its alias.
         * @param soundAlias The alias of the sound.
         * @return The unique ID of the requested sound.
		 */
        static std::size_t GetSoundId(const std::string& soundAlias);

        /**
         * @brief Retrieve a sound alias for provided ID.
         * @param soundId The ID of the sound that to retrieve.
         * @return Sound alias.
         */
        static std::string GetSoundAlias(size_t soundId);

        /**
         * @brief Retrieve all sound aliases.
         * @return Vector of strings containing all sound aliases.
         */
        static std::vector<std::string> GetSoundAliases();

        /**
         * @brief Load a music track and register it under an alias.
         *
         * Loads a streamed music resource from the given file path and stores it internally,
         * making it accessible via the provided alias. Music is streamed from disk (not fully
         * loaded into memory), which is suitable for long background tracks.
         *
         * Notes:
         * - The alias must be unique within the music collection. If an alias already exists,
         *   it will be reassigned to the newly loaded track.
         * - The file must be a format supported by the audio backend (for example: OGG, FLAC, WAV;
         *   MP3 support may depend on your build/configuration).
         * - On failure, the method logs an error and does not register an alias.
         *
         * @param alias A unique name used to reference the music track later.
         * @param path Filesystem path to the music file.
         */
        static void LoadMusic(const std::string& alias, const std::string& path);

        /**
         * @brief Check if a music track exists by its alias.
         * @param alias The unique alias of the music track.
         * @return true if the music track exists, false otherwise.
         */
        static bool MusicExists(const std::string& alias);

        /**
         * @brief Retrieve a music track by its alias.
         *
         * Returns a reference to the sf::Music object previously loaded and registered
         * with LoadMusic. The music is streamed from disk.
         *
         * Precondition: MusicExists(alias) should be true; otherwise this may throw or fail.
         *
         * @param alias The alias of the music track to retrieve.
         * @return Reference to the requested sf::Music instance.
         */
        static Files::Music& GetMusic(const std::string& alias);

        /**
         * @brief Retrieve all music track aliases currently registered.
         *
         * Returns a list of alias strings for every music track that has been
         * successfully loaded via LoadMusic and is available for retrieval.
         *
         * @return Vector of strings containing all music aliases.
         */
        static std::vector<std::string> GetMusicAliases();

        /**
         * @brief Load an Emitter from a JSON file and register it under an alias.
         *
         * The referenced texture must already be loaded in the Assets manager before calling this,
         * as deserialization resolves the texture by alias.
         *
         * @param alias Unique name used to reference the emitter later.
         * @param path Filesystem path to the emitter file (.emitter).
         * @return ID of the loaded emitter. Returns Config::INVALID_ID on failure.
         */
        static std::size_t LoadEmitter(const std::string& alias, const std::string& path);

        /**
         * @brief Serialize an Emitter to a JSON file in the project's emitters directory.
         *
         * The file is written to: rootDirectory / assets / emitters / fileName.lowemitter
         * The directory is created if it does not exist.
         * On success, Emitter::Path is updated to reflect the written file path.
         *
         * @param emitter Emitter to save. Its Path field will be updated on success.
         * @param projectDirectory Root directory of the project (i.e. Game::ProjectDirectory).
         * @param fileName Name of the output file, without extension.
         * @return True on success. False if the file could not be opened or written.
         */
        static bool SaveEmitter(Particles::Emitter& emitter, const std::filesystem::path& projectDirectory,
                                const std::string& fileName);

        /**
         * @brief Unload an emitter by its ID.
         *
         * Removes the emitter from the internal store and clears its alias mapping.
         * Any ParticleComponent still referencing this ID will have a dangling EmitterId.
         * @param emitterId ID returned by LoadEmitter.
         */
        static void UnloadEmitter(std::size_t emitterId);

        /**
         * @brief Unload an emitter by its alias.
         *
         * Removes the emitter from the internal store and clears its alias mapping.
         * Any ParticleComponent still referencing this emitter will have a dangling EmitterId.
         * @param emitterAlias Alias registered with LoadEmitter.
         */
        static void UnloadEmitter(const std::string& emitterAlias);

        /**
         * @brief Check if an emitter with the given alias is loaded.
         * @param emitterAlias Alias to look up.
         * @return True if an emitter with that alias exists, false otherwise.
         */
        static bool EmitterExists(const std::string& emitterAlias);

        /**
         * @brief Retrieve an Emitter by its ID.
         * @param emitterId ID returned by LoadEmitter.
         * @return Reference to the requested Emitter.
         */
        static Particles::Emitter& GetEmitter(std::size_t emitterId);

        /**
         * @brief Retrieve an Emitter by its alias.
         * @param emitterAlias Alias registered with LoadEmitter.
         * @return Reference to the requested Emitter.
         */
        static Particles::Emitter& GetEmitter(const std::string& emitterAlias);

        /**
         * @brief Retrieve the alias of an Emitter by its ID.
         * @param emitterId ID of the Emitter.
         * @return Alias string registered with LoadEmitter.
         */
        static std::string GetEmitterAlias(std::size_t emitterId);

        /**
         * @brief Retrieve the ID of an Emitter by its alias.
         * @param emitterAlias Alias registered with LoadEmitter.
         * @return ID of the Emitter.
         */
        static std::size_t GetEmitterId(const std::string& emitterAlias);

        /**
         * @brief Retrieve all registered emitter aliases.
         * @return Vector of alias strings, in unspecified order.
         */
        static std::vector<std::string> GetEmitterAliases();

        /**
         * @brief Serialize all loaded assets to JSON format.
         *
         * This method generates a JSON representation of all loaded assets, including textures, sounds, fonts, and tile maps.
         * The resulting JSON can be used for saving or transferring asset data.
         *
         * @return A string containing the serialized JSON representation of the assets.
		 */
        static nlohmann::ordered_json SerializeToJSON(const std::filesystem::path& rootDirectory);

        /**
         * @brief Load assets from a JSON object.
         *
         * This method populates the asset manager with assets defined in the provided JSON object.
         *
         * @param assetsJson The JSON object containing asset definitions.
         * @param assetDirectory
         * @return true if assets were loaded successfully, false otherwise.
		 */
        static bool LoadFromJSON(const nlohmann::basic_json<nlohmann::ordered_map>& assetsJson,
                                 const std::filesystem::path& assetDirectory);

        /**
         * @brief Unload all loaded assets, including textures, sounds, fonts, and tile maps and others.
         *
         * This method clears all internal storage and resets the asset manager to its initial state.
         */
        static void UnloadAll();

    protected:
        Assets();

        Assets(const Assets&) = delete;

        Assets& operator=(const Assets&) = delete;

        /**
         * @brief Programmatically create default assets.
         */
        void CreateDefaultAssets();

        /**
         * @brief Retrieve static instance of Asset Manager.
         * @return Reference to the static instance.
         */
        static Assets* GetInstance() {
            static Assets instance;
            return &instance;
        }

        static void LoadTerrainLayerData(const Terrain::LayerDefinition* terrainLayerDefinition, Terrain::TileMap* map);

        static void LoadFeatureLayerData(const Terrain::LayerDefinition* featuresLayerDefinition,
                                         Terrain::TileMap* map);

        static void ReadNavDataForLayer(Terrain::TileMap* map, Terrain::Layer* layer,
                                        const Terrain::LayerDefinition* layerDefinition);

        std::vector<std::unique_ptr<Terrain::TileMap>> _maps;
        std::unordered_map<std::string, size_t> _mapAliases;

        std::vector<std::unique_ptr<Files::Texture>> _textures;
        std::unordered_map<std::string, size_t> _textureAliases;
        std::unordered_map<size_t, std::unique_ptr<Animation::SpriteSheet>> _spriteSheets;

        std::vector<std::unique_ptr<sf::Font>> _fonts;
        std::unordered_map<std::string, size_t> _fontAliases;

        std::vector<std::unique_ptr<Files::SoundBuffer>> _sounds;
        std::unordered_map<std::string, size_t> _soundAliases;

        std::vector<std::unique_ptr<Files::Music>> _music;
        std::unordered_map<std::string, size_t> _musicAliases;

        std::vector<std::unique_ptr<Particles::Emitter>> _emitters;
        std::unordered_map<std::string, size_t> _emitterAliases;
    };
}

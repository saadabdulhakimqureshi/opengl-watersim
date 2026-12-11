#include <glm/glm.hpp>
#include <glm/gtc/random.hpp>
#include <vector>

using namespace std;

// Worley noise generation for faking caustics at the pond floor

// Pick one random point in [0, 1] per grid cell.
vector<vector<glm::vec2>> generateFeatureGrid(int size)
{
    vector<vector<glm::vec2>> featureGrid(size, vector<glm::vec2>(size));

    for (int x = 0; x < size; ++x)
    {
        for (int y = 0; y < size; ++y)
        {
            featureGrid[x][y] = glm::vec2(glm::linearRand(0.0f, 1.0f), glm::linearRand(0.0f, 1.0f));
        }
    }

    return featureGrid;
}

// Find the nearest feature point, wrapping nonnegative UVs for tiling.
float worleyNoiseValue(const vector<vector<glm::vec2>> &featureGrid, float normalized_x, float normalized_y)
{
    const int gridWidth = static_cast<int>(featureGrid.size());
    const int gridHeight = static_cast<int>(featureGrid[0].size());

    const float x = std::fmod(normalized_x, 1.0f) * gridWidth;
    const float y = std::fmod(normalized_y, 1.0f) * gridHeight;

    const int start_x = static_cast<int>(std::floor(x));
    const int start_y = static_cast<int>(std::floor(y));

    float minDist = std::numeric_limits<float>::max();

    // Search the surrounding 3x3 grid cells for the closest feature point
    for (int offset_x = -1; offset_x <= 1; ++offset_x)
    {
        for (int offset_y = -1; offset_y <= 1; ++offset_y)
        {
            const int cell_x = start_x + offset_x;
            const int cell_y = start_y + offset_y;

            // Wrap cell indices across grid boundaries
            const int wrapped_x = (cell_x + gridWidth) % gridWidth;
            const int wrapped_y = (cell_y + gridHeight) % gridHeight;

            const glm::vec2 feature = glm::vec2(cell_x, cell_y) + featureGrid[wrapped_x][wrapped_y];
            const float distance = glm::distance(glm::vec2(x, y), feature);

            minDist = std::min(minDist, distance);
        }
    }

    // Normalize distance to [0, 1]
    return glm::clamp(minDist / glm::sqrt(2.0f), 0.0f, 1.0f);
}

// Build a size x size Worley texture with resolution texels per grid cell.
// For seamless tiling, size must be a multiple of each grid dimension * resolution.
vector<float> createWorleyTexture(const vector<vector<glm::vec2>> &featureGrid, int size, int resolution)
{
    if (size <= 0 || resolution <= 0 || featureGrid.empty() || featureGrid[0].empty())
        return {};

    vector<float> texels(size * size);

    const int gridWidth = resolution * static_cast<int>(featureGrid.size());
    const int gridHeight = resolution * static_cast<int>(featureGrid[0].size());

    for (int y = 0; y < size; ++y)
    {
        const float normalized_y = static_cast<float>(y) / gridHeight;
        for (int x = 0; x < size; ++x)
        {
            const float normalized_x = static_cast<float>(x) / gridWidth;
            texels[(y * size) + x] = worleyNoiseValue(featureGrid, normalized_x, normalized_y);
        }
    }

    return texels;
}
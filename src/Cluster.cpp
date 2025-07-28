#include "Cluster/Cluster.h"
#include <numeric>
#include <cmath>
#include <map>

#include <fstream>
#include <iostream>


Cluster::Cluster() {}

void Cluster::addVoxel(const voxel& v) {
    data.push_back(v);
}

point Cluster::getCOG() const {
    if (data.empty()) {
        return { -1, 0.0f, 0.0f, 0.0f, 0.0f };
    }

    float sumX = 0.0f;
    float sumY = 0.0f;
    float sumZ = 0.0f;
    float sumValue = 0.0f;

    for (const auto& v : data) {
        sumX += v.x * v.value;
        sumY += v.y * v.value;
        sumZ += v.z * v.value;
        sumValue += v.value;
    }

    float cogX = sumX / sumValue;
    float cogY = sumY / sumValue;
    float cogZ = sumZ / sumValue;

    return { 0, cogX, cogY, cogZ, sumValue };
}

int Cluster::getSize() const {
    return data.size();
}

int Cluster::getHeight() const {
    if (data.empty()) return 0;

    int minY = data[0].y;
    int maxY = data[0].y;

    for (const auto& v : data) {
        minY = std::min(minY, v.y);
        maxY = std::max(maxY, v.y);
    }

    return maxY - minY + 1;
}

int Cluster::getWidth() const {
    if (data.empty()) return 0;

    int minX = data[0].x;
    int maxX = data[0].x;

    for (const auto& v : data) {
        minX = std::min(minX, v.x);
        maxX = std::max(maxX, v.x);
    }

    return maxX - minX + 1;
}

int Cluster::getDepth() const {
    if (data.empty()) return 0;

    int minZ = data[0].z;
    int maxZ = data[0].z;

    for (const auto& v : data) {
        minZ = std::min(minZ, v.z);
        maxZ = std::max(maxZ, v.z);
    }

    return maxZ - minZ + 1;
}

std::vector<point> Cluster::getCOGProfile() const {
    if (data.empty()) return {};

    std::map<int, std::vector<voxel>> zSlices;
    for (const auto& v : data) {
        zSlices[v.z].push_back(v);
    }

    std::vector<point> profile;
    int idCounter = 1;
    for (auto const& [z, slice] : zSlices) {
        float sumX = 0.0f;
        float sumY = 0.0f;
        float sumValue = 0.0f;

        for (const auto& v : slice) {
            sumX += v.x * v.value;
            sumY += v.y * v.value;
            sumValue += v.value;
        }

        float cogX = sumX / sumValue;
        float cogY = sumY / sumValue;

        profile.push_back({ idCounter++, cogX, cogY, (float)z, sumValue });
    }

    return profile;
}

const std::vector<voxel>& Cluster::getData() const {
    return data;
}

std::vector<voxel>& Cluster::getData() {
    return data;
}

void Cluster::translate(int dx, int dy, int dz) {
    for (auto& v : data) {
        v.x += dx;
        v.y += dy;
        v.z += dz;
    }
}




bool SaveClusters(const std::vector<Cluster>& input, const std::string& filename) {
    std::ofstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open file for saving clusters." << std::endl;
        return false;
    }

    // クラスタの数を書き込む
    int numClusters = input.size();
    file.write(reinterpret_cast<const char*>(&numClusters), sizeof(numClusters));

    // 各クラスタを書き込む
    for (const Cluster cluster : input) {
        const std::vector<voxel>& voxels = cluster.getData();
        int numVoxels = voxels.size();

        // ボクセル数を書き込む
        file.write(reinterpret_cast<const char*>(&numVoxels), sizeof(numVoxels));

        // 各ボクセルを書き込む
        for (const voxel voxel : voxels) {
            file.write(reinterpret_cast<const char*>(&voxel), sizeof(voxel));
        }
    }

    file.close();
    return true;
}

std::vector<Cluster> LoadClusters(const std::string& filename) {
    std::vector<Cluster> clusters;
    std::ifstream file(filename, std::ios::binary);
    if (!file.is_open()) {
        std::cerr << "Error: Could not open file for loading clusters." << std::endl;
        return clusters;
    }

    int numClusters;
    file.read(reinterpret_cast<char*>(&numClusters), sizeof(numClusters));

    clusters.reserve(numClusters); // 事前にメモリを確保

    for (int i = 0; i < numClusters; ++i) {
        Cluster cluster;
        int numVoxels;
        file.read(reinterpret_cast<char*>(&numVoxels), sizeof(numVoxels));

        cluster.getData().reserve(numVoxels); // 事前にメモリを確保

        for (int j = 0; j < numVoxels; ++j) {
            voxel v;
            file.read(reinterpret_cast<char*>(&v), sizeof(voxel));
            cluster.addVoxel(v);
        }
        clusters.push_back(cluster);
    }

    file.close();
    return clusters;
}
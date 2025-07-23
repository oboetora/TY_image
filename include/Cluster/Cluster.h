#ifndef CLUSTER_H
#define CLUSTER_H

#include "../Image/ImageND.h"
#include <string>
#include <vector>

struct point {
    int id;
    float x;
    float y;
    float z;
    float value;
};

struct voxel {
    int x;
    int y;
    int z;
    float value;
};

class Cluster {
private:
    std::vector<voxel> data;

public:
    Cluster();
    ~Cluster() = default;

    void addVoxel(const voxel& v);
    point getCOG();
    int getSize() const;
    int getHeight();
    int getWidth();
    int getDepth();
    std::vector<point> getCOGProfile();

    const std::vector<voxel>& getData() const;
    std::vector<voxel>& getData();
};

bool SaveClusters(const std::vector<Cluster>& input, const std::string& filename);
std::vector<Cluster> LoadClusters(const std::string &filename);


#endif // CLUSTER_H
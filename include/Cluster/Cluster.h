#ifndef CLUSTER_H
#define CLUSTER_H

#include "../Image/ImageND.h"
#include <string>
#include <vector>
#include "utility.h"



class Cluster {
private:
    std::vector<voxel> data;

public:
    Cluster();
    ~Cluster() = default;

    void addVoxel(const voxel& v);
    point getCOG() const;
    int getSize() const;
    int getHeight() const;
    int getWidth() const;
    int getDepth() const;
    std::vector<point> getCOGProfile() const;

    const std::vector<voxel>& getData() const;
    std::vector<voxel>& getData();

    void translate(int dx, int dy, int dz);
};

bool SaveClusters(const std::vector<Cluster>& input, const std::string& filename);
std::vector<Cluster> LoadClusters(const std::string &filename);


#endif // CLUSTER_H
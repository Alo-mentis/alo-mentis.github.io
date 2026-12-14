// A self-contained scene viewer for the CS 330 artifact.
// This replacement does not use the unavailable course graphics utilities,
// OpenGL, GLM, GLFW or other third-party libraries.
// Build: g++ -std=c++17 -O2 -Wall -Wextra standalone/scene_viewer.cpp -o scene_viewer
#include "../Source/SpatialIndex.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

using spatial::Vec3;

namespace {
constexpr float kPi = 3.14159265358979323846f;
constexpr float kNear = 0.2f;
constexpr float kFar = 200.0f;
constexpr int kWidth = 1200;
constexpr int kHeight = 720;

Vec3 add(Vec3 a, Vec3 b) { return {a.x+b.x, a.y+b.y, a.z+b.z}; }
Vec3 sub(Vec3 a, Vec3 b) { return {a.x-b.x, a.y-b.y, a.z-b.z}; }
Vec3 mul(Vec3 a, float n) { return {a.x*n, a.y*n, a.z*n}; }
float dot(Vec3 a, Vec3 b) { return a.x*b.x + a.y*b.y + a.z*b.z; }
Vec3 cross(Vec3 a, Vec3 b) { return {a.y*b.z-a.z*b.y, a.z*b.x-a.x*b.z, a.x*b.y-a.y*b.x}; }
Vec3 norm(Vec3 a) { const float d = std::sqrt(dot(a,a)); return d > 1e-8f ? mul(a,1.0f/d) : Vec3{}; }

struct Transform {
    Vec3 pos{}, rot{}, scale{1,1,1}, color{0.8f,0.8f,0.8f};
};

struct SceneObject {
    const char* name;
    enum class Shape { Box, Plane, Cylinder, Taper, Leaf } shape;
};

const std::array<SceneObject,21> kObjects{{
    {"floorPlane", SceneObject::Shape::Plane},
    {"deskTop", SceneObject::Shape::Box},
    {"shelfTop", SceneObject::Shape::Box},
    {"shelfBack", SceneObject::Shape::Box},
    {"shelfLeft", SceneObject::Shape::Box},
    {"shelfRight", SceneObject::Shape::Box},
    {"backboard", SceneObject::Shape::Box},
    {"legFL", SceneObject::Shape::Box},
    {"legFR", SceneObject::Shape::Box},
    {"legRL", SceneObject::Shape::Box},
    {"legRR", SceneObject::Shape::Box},
    {"legSideL", SceneObject::Shape::Box},
    {"legSideR", SceneObject::Shape::Box},
    {"lampBaseCyl", SceneObject::Shape::Cylinder},
    {"lampBaseTaper", SceneObject::Shape::Taper},
    {"lampShadeTaper", SceneObject::Shape::Taper},
    {"plantPot", SceneObject::Shape::Box},
    {"stem1", SceneObject::Shape::Cylinder},
    {"stem2", SceneObject::Shape::Cylinder},
    {"leaf1", SceneObject::Shape::Leaf},
    {"leaf2", SceneObject::Shape::Leaf}
}};

std::map<std::string,Transform> loadScene(const std::string& file) {
    std::ifstream in(file);
    if (!in) throw std::runtime_error("Cannot open scene config: " + file);
    std::map<std::string,Transform> config;
    std::string line;
    while (std::getline(in,line)) {
        line = line.substr(0,line.find('#'));
        const std::size_t eq = line.find('=');
        const std::size_t point = line.find('.');
        if (eq == std::string::npos || point == std::string::npos || point > eq) continue;
        auto trim = [](std::string value) {
            const auto first = value.find_first_not_of(" \t\r\n");
            if (first == std::string::npos) return std::string{};
            const auto last = value.find_last_not_of(" \t\r\n");
            return value.substr(first,last-first+1);
        };
        const std::string name = trim(line.substr(0,point));
        const std::string field = trim(line.substr(point+1,eq-point-1));
        if (name.rfind("light",0) == 0) continue;
        std::istringstream numbers(line.substr(eq+1));
        Vec3 value;
        if (!(numbers >> value.x >> value.y >> value.z)) continue;
        Transform& transform = config[name];
        if (field == "pos") transform.pos = value;
        else if (field == "rot") transform.rot = value;
        else if (field == "scl") transform.scale = value;
        else if (field == "color") transform.color = value;
    }
    for (const auto& object : kObjects) {
        if (config.find(object.name) == config.end()) {
            throw std::runtime_error(std::string("Missing transform: ") + object.name);
        }
    }
    return config;
}

Vec3 transform(Vec3 local, const Transform& x) {
    // This matches the original model order: T * Rx * Ry * Rz * S.
    local = {local.x*x.scale.x, local.y*x.scale.y, local.z*x.scale.z};
    const float ax = x.rot.x*kPi/180, ay = x.rot.y*kPi/180, az = x.rot.z*kPi/180;
    const Vec3 z{local.x*std::cos(az)-local.y*std::sin(az),
                 local.x*std::sin(az)+local.y*std::cos(az),local.z};
    const Vec3 y{z.x*std::cos(ay)+z.z*std::sin(ay),z.y,
                 -z.x*std::sin(ay)+z.z*std::cos(ay)};
    const Vec3 r{y.x,y.y*std::cos(ax)-y.z*std::sin(ax),
                 y.y*std::sin(ax)+y.z*std::cos(ax)};
    return add(r,x.pos);
}

spatial::Aabb boundsFor(const Transform& x) {
    spatial::Aabb b{{1e9f,1e9f,1e9f},{-1e9f,-1e9f,-1e9f}};
    for (int i=0;i<8;i++) {
        const Vec3 v = transform({i&1 ? 1.0f:-1.0f,
                                  i&2 ? 1.0f:-1.0f,
                                  i&4 ? 1.0f:-1.0f},x);
        b.min = {std::min(b.min.x,v.x),std::min(b.min.y,v.y),std::min(b.min.z,v.z)};
        b.max = {std::max(b.max.x,v.x),std::max(b.max.y,v.y),std::max(b.max.z,v.z)};
    }
    return b;
}

struct Camera {
    Vec3 eye{}, forward{}, right{}, up{};
    float tanVertical = std::tan(30.0f*kPi/180);
    float tanHorizontal = tanVertical*static_cast<float>(kWidth)/kHeight;
    explicit Camera(const std::string& preset) {
        Vec3 target{0,-5,-1};
        if (preset == "overview") eye={34,20,45};
        else if (preset == "side") eye={54,12,0};
        else if (preset == "back") eye={-25,17,-46};
        else if (preset == "detail") {
            eye={-6,9,14}; target={-6,2,-4};
            tanVertical=std::tan(20.0f*kPi/180);
            tanHorizontal=tanVertical*static_cast<float>(kWidth)/kHeight;
        } else throw std::runtime_error("Unknown camera preset: " + preset);
        forward=norm(sub(target,eye));
        right=norm(cross(forward,{0,1,0}));
        up=norm(cross(right,forward));
    }
    spatial::Frustum frustum() const {
        spatial::Frustum result;
        auto plane = [&](int index, Vec3 inward, Vec3 point) {
            inward=norm(inward);
            result.planes[index]={inward,-dot(inward,point)};
        };
        plane(0,add(right,mul(forward,tanHorizontal)),eye);
        plane(1,add(mul(right,-1),mul(forward,tanHorizontal)),eye);
        plane(2,add(up,mul(forward,tanVertical)),eye);
        plane(3,add(mul(up,-1),mul(forward,tanVertical)),eye);
        plane(4,forward,add(eye,mul(forward,kNear)));
        plane(5,mul(forward,-1),add(eye,mul(forward,kFar)));
        return result;
    }
    struct Screen { float x=0,y=0,depth=0; };
    Screen project(Vec3 world) const {
        const Vec3 v=sub(world,eye);
        const float depth=dot(v,forward);
        const float z=std::max(depth,kNear);
        return {kWidth*(0.5f+dot(v,right)/(2*z*tanHorizontal)),
                kHeight*(0.5f-dot(v,up)/(2*z*tanVertical)),depth};
    }
};

struct Face {
    std::vector<Vec3> vertices;
    Vec3 color;
    std::string name;
    float depth=0;
    float brightness=1;
};

void face(std::vector<Face>& faces, const Transform& x,
          std::initializer_list<Vec3> vertices, const std::string& name) {
    Face result;
    result.name=name;
    result.color=x.color;
    for (Vec3 vertex:vertices) result.vertices.push_back(transform(vertex,x));
    if (result.vertices.size()>=3) {
        const Vec3 normal=norm(cross(sub(result.vertices[1],result.vertices[0]),
                                     sub(result.vertices[2],result.vertices[0])));
        const Vec3 light=norm({-0.4f,1.0f,0.8f});
        result.brightness=std::max(0.35f,std::min(1.12f,0.68f+0.48f*dot(normal,light)));
    }
    faces.push_back(std::move(result));
}

void meshFaces(std::vector<Face>& faces, const SceneObject& object,
               const Transform& x) {
    const std::string name=object.name;
    constexpr float h=0.5f;
    if (object.shape==SceneObject::Shape::Plane) {
        face(faces,x,{{-h,0,-h},{h,0,-h},{h,0,h},{-h,0,h}},name);
    } else if (object.shape==SceneObject::Shape::Box) {
        face(faces,x,{{-h,-h,h},{h,-h,h},{h,h,h},{-h,h,h}},name);
        face(faces,x,{{h,-h,-h},{-h,-h,-h},{-h,h,-h},{h,h,-h}},name);
        face(faces,x,{{h,-h,h},{h,-h,-h},{h,h,-h},{h,h,h}},name);
        face(faces,x,{{-h,-h,-h},{-h,-h,h},{-h,h,h},{-h,h,-h}},name);
        face(faces,x,{{-h,h,h},{h,h,h},{h,h,-h},{-h,h,-h}},name);
        face(faces,x,{{-h,-h,-h},{h,-h,-h},{h,-h,h},{-h,-h,h}},name);
    } else if (object.shape==SceneObject::Shape::Leaf) {
        face(faces,x,{{0,h,0},{-h,0,0},{0,-h,0},{h,0,0}},name);
    } else {
        const int sides=14;
        const float lower=0.5f;
        const float upper=object.shape==SceneObject::Shape::Taper ? 0.25f:0.5f;
        for (int i=0;i<sides;i++) {
            const float a=2*kPi*i/sides,b=2*kPi*(i+1)/sides;
            face(faces,x,{{lower*std::cos(a),-h,lower*std::sin(a)},
                          {lower*std::cos(b),-h,lower*std::sin(b)},
                          {upper*std::cos(b),h,upper*std::sin(b)},
                          {upper*std::cos(a),h,upper*std::sin(a)}},name);
        }
        // A simple top cap is enough for the software preview.
        for (int i=1;i<sides-1;i++) {
            const float a=0,b=2*kPi*i/sides,c=2*kPi*(i+1)/sides;
            face(faces,x,{{upper*std::cos(a),h,upper*std::sin(a)},
                          {upper*std::cos(b),h,upper*std::sin(b)},
                          {upper*std::cos(c),h,upper*std::sin(c)}},name);
        }
    }
}

std::string rgb(Vec3 color, float brightness) {
    auto channel=[&](float c) { return std::max(0,std::min(255,static_cast<int>(c*brightness*255))); };
    return "rgb("+std::to_string(channel(color.x))+","+
        std::to_string(channel(color.y))+","+
        std::to_string(channel(color.z))+")";
}

void renderSvg(const std::string& path, const std::vector<Face>& sceneFaces,
               const Camera& camera, const std::string& mode,
               std::size_t submitted, const spatial::QueryStats& stats) {
    std::vector<Face> faces=sceneFaces;
    for (Face& f:faces) {
        f.depth=0;
        for (Vec3 p:f.vertices) f.depth+=camera.project(p).depth;
        f.depth/=static_cast<float>(f.vertices.size());
    }
    std::stable_sort(faces.begin(),faces.end(),
        [](const Face& a,const Face& b){return a.depth>b.depth;});
    std::ofstream out(path);
    if (!out) throw std::runtime_error("Cannot write: " + path);
    out << "<svg xmlns=\"http://www.w3.org/2000/svg\" width=\""<<kWidth
        <<"\" height=\""<<kHeight<<"\" viewBox=\"0 0 "<<kWidth<<" "<<kHeight<<"\">\n"
        <<"<defs><linearGradient id=\"sky\" x2=\"0\" y2=\"1\">"
        <<"<stop stop-color=\"#0c1b2e\"/><stop offset=\"1\" stop-color=\"#273d55\"/>"
        <<"</linearGradient></defs><rect width=\"100%\" height=\"100%\" fill=\"url(#sky)\"/>\n";
    for (const Face& f:faces) {
        // Reject faces behind the camera. Remaining shapes use the painter's algorithm.
        if (f.depth<=kNear) continue;
        out << "<polygon points=\""<<std::fixed<<std::setprecision(1);
        for (Vec3 point:f.vertices) {
            const auto p=camera.project(point);
            out<<p.x<<","<<p.y<<" ";
        }
        out << "\" fill=\""<<rgb(f.color,f.brightness)
            <<"\" stroke=\"#233347\" stroke-opacity=\".38\" stroke-width=\".8\"/>\n";
    }
    out << "<rect x=\"22\" y=\"22\" width=\"480\" height=\"105\" rx=\"13\" fill=\"#091525\" fill-opacity=\".86\"/>\n"
        <<"<text x=\"40\" y=\"59\" fill=\"#f5f7ff\" font-family=\"Arial,sans-serif\" font-size=\"25\" font-weight=\"bold\">CS 330 Workspace</text>\n"
        <<"<text x=\"40\" y=\"87\" fill=\"#a7e9e0\" font-family=\"Arial,sans-serif\" font-size=\"17\">"
        <<"Octree culling "<<mode<<"  |  Drawn "<<submitted<<"/"<<kObjects.size()<<" objects</text>\n"
        <<"<text x=\"40\" y=\"109\" fill=\"#c9d3df\" font-family=\"Arial,sans-serif\" font-size=\"14\">"
        <<"Nodes visited: "<<stats.nodesVisited<<"  |  Bounds tested: "<<stats.objectsTested<<"</text></svg>\n";
}
} // namespace

int main(int argc,char** argv) {
    try {
        std::string config="scene.cfg",cameraName="overview",output="scene.svg";
        bool culling=true, verify=false;
        for (int i=1;i<argc;i++) {
            const std::string arg=argv[i];
            if (arg.rfind("--config=",0)==0) config=arg.substr(9);
            else if (arg.rfind("--camera=",0)==0) cameraName=arg.substr(9);
            else if (arg.rfind("--output=",0)==0) output=arg.substr(9);
            else if (arg=="--no-culling") culling=false;
            else if (arg=="--verify") verify=true;
            else if (arg=="--help") {
                std::cout<<"Usage: scene_viewer [--config=scene.cfg] "
                    "[--camera=overview|side|back|detail] [--output=scene.svg] "
                    "[--no-culling] [--verify]\n";
                return 0;
            } else throw std::runtime_error("Unknown option: "+arg);
        }

        const auto configData=loadScene(config);
        std::vector<spatial::Item> items;
        for (std::size_t i=0;i<kObjects.size();++i) {
            items.push_back({i,boundsFor(configData.at(kObjects[i].name))});
        }
        spatial::Octree tree(4,7);
        tree.build(items);
        const Camera camera(cameraName);
        std::vector<bool> visible(kObjects.size(),!culling);
        spatial::QueryStats stats;
        if (culling) {
            for (std::size_t id:tree.query(camera.frustum(),&stats)) visible.at(id)=true;
        }
        if (verify && culling) {
            for (std::size_t i=0;i<items.size();++i) {
                const bool direct=camera.frustum().intersects(items[i].bounds);
                if (visible[i]!=direct) throw std::runtime_error(
                    "Octree visibility differs from a full scan for " +
                    std::string(kObjects[i].name));
            }
            std::cout<<"PASS: octree matches the full scene scan.\n";
        }

        std::vector<Face> faces;
        std::size_t drawn=0;
        for (std::size_t i=0;i<kObjects.size();++i) {
            if (!visible[i]) continue;
            meshFaces(faces,kObjects[i],configData.at(kObjects[i].name));
            ++drawn;
        }
        renderSvg(output,faces,camera,culling?"ON":"OFF",drawn,stats);
        std::cout<<"Rendered "<<output<<" with "<<drawn<<"/"<<kObjects.size()
                 <<" objects. Octree visited "<<stats.nodesVisited
                 <<" nodes and tested "<<stats.objectsTested<<" object bounds.\n";
    } catch (const std::exception& e) {
        std::cerr<<"Viewer error: "<<e.what()<<"\n";
        return 1;
    }
}

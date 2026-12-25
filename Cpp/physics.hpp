#pragma once
#include "raylib.h"
#include "raymath.h"
#include <array>
#include <vector>
#include <random>
#include <cmath>
#include <algorithm>
using namespace std;
using V = Vector3;
using Q = Quaternion;
struct Solid {
    vector<V> vertices, normals;
    vector<array<int, 3>> triangles;
    vector<V> axes, edges;
    Solid(bool path) {
        if (!path) {
            normals = {{0, 0, 1}, {1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {-1, 0, 0}, {0, 0, -1}};
            for (float x : {-.5f, .5f})
                for (float y : {-.5f, .5f})
                    for (float z : {-.5f, .5f})
                        vertices.push_back({x, y, z});
        } else {
            for (float a : {1.f, -1.f})
                for (float b : {1.618034f, -1.618034f})
                    for (V v : {V{0, a, b}, V{a, b, 0}, V{b, 0, a}})
                        vertices.push_back(Vector3Normalize(v) * .66f);
            auto nearEdge = [&](int i, int j) { return Vector3Distance(vertices[i], vertices[j]) < .70f; };
            for (int i = 0; i < 12; i++)
                for (int j = i + 1; j < 12; j++)
                    for (int k = j + 1; k < 12; k++)
                        if (nearEdge(i, j) && nearEdge(i, k) && nearEdge(j, k)) {
                            triangles.push_back({i, j, k});
                            normals.push_back(Vector3Normalize(vertices[i] + vertices[j] + vertices[k]));
                        }
        }
        auto uniqueAxis = [](vector<V> &set, V v) {
            v = Vector3Normalize(v);
            for (V a : set)
                if (abs(Vector3DotProduct(v,a)) > .99999f) return;
            set.push_back(v);
        };
        for (V n : normals) uniqueAxis(axes, n);
        if (!path) edges = axes;
        for (auto f : triangles)
            for (int i=0; i<3; ++i)
                uniqueAxis(edges, vertices[f[i]] - vertices[f[(i+1)%3]]);
    }
    int top(Q q) const {
        float best = -2;
        int idx = 0;
        for (int i = 0; i < normals.size(); i++) {
            float z = Vector3RotateByQuaternion(normals[i], q).z;
            if (z > best) {
                idx = i;
                best = z;
            }
        }
        return idx + 1;
    }
};
inline const Solid cube(false), ico(true);
struct Toss {
    array<Q,145> frames{};
    array<V,145> centers{};
    array<float,145> lift{}, floorImpulse{}, wallImpulse{}, pairImpulse{};
    int face = 0;
    Toss() = default;
    explicit Toss(unsigned seed, bool path = false);
};
inline float trayScale(int n) { return n>16 ? 210.f/ceil(sqrtf(float(n))) : n <= 4 ? 100 : n <= 6 ? 85 : n <= 9 ? 75 : 60; }

namespace rigid {
inline float dot(V a,V b) { return Vector3DotProduct(a,b); }
inline V cross(V a,V b) { return Vector3CrossProduct(a,b); }
// Both solids have isotropic inertia and central symmetry.
struct Body {
    V p{}, v{}, w{};
    Q q{};
    float invI;
    array<V,12> r;
    array<V,10> axes;
    array<V,15> edges;
    void rotate(const Solid &s) {
        auto rot = [&](V a){return Vector3RotateByQuaternion(a,q);};
        transform(s.vertices.begin(),s.vertices.end(),r.begin(),rot);
        transform(s.axes.begin(),s.axes.end(),axes.begin(),rot);
        transform(s.edges.begin(),s.edges.end(),edges.begin(),rot);
    }
    V support(const Solid &s,V n) const {
        float best = -10;
        V sum{};
        int count = 0;
        for (int i=0;i<s.vertices.size();++i) {
            float d = dot(r[i],n);
            if (d > best + .002f) { best=d; sum=r[i]; count=1; }
            else if (abs(d-best)<.002f) { sum=sum+r[i]; ++count; }
        }
        return sum*(1.f/count);
    }
    V velocity(V arm) const { return v+cross(w,arm); }
    float massTerm(V arm,V n) const { return 1+invI*Vector3LengthSqr(cross(arm,n)); }
    void kick(V arm,V j) { v=v+j; w=w+cross(arm,j)*invI; }
};
// Contact normal points toward A. Static planes have infinite mass.
inline float resolve(Body &a, Body *b, V n, V ra, V rb, float restitution) {
    auto speed = [&] { return a.velocity(ra)-(b ? b->velocity(rb) : V{}); };
    auto mass = [&](V dir){ return a.massTerm(ra,dir)+(b ? b->massTerm(rb,dir) : 0.f); };
    auto apply = [&](V j){ a.kick(ra,j); if(b) b->kick(rb,j*(-1.f)); };
    float vn = dot(speed(),n);
    if (vn>=0) return 0;
    float impulse = -vn*(1+(vn < -2 ? restitution : 0))/mass(n);
    apply(n*impulse);
    V dv=speed(), tangent=dv-n*dot(dv,n);
    float len=Vector3Length(tangent);
    if (len>.0001f) {
        V dir=tangent*(1/len);
        apply(dir*(-min(.34f*impulse,len/mass(dir))));
    }
    return impulse;
}
inline float collide(const Solid &s, Body &a, Body &b) {
    V delta=a.p-b.p;
    if(Vector3LengthSqr(delta)>4*Vector3LengthSqr(s.vertices[0])) return 0;
    float depth=10;
    V normal{};
    // Separating axes are face normals and all nonparallel edge cross products.
    auto test = [&](V n) {
        float l=Vector3LengthSqr(n);
        if(l<1e-7f) return true;
        n=n*(1/sqrtf(l));
        float x=0,y=0;
        for(int i=0;i<s.vertices.size();++i) {
            x=max(x,dot(a.r[i],n));
            y=max(y,dot(b.r[i],n));
        }
        float d=dot(delta,n), overlap=x+y-abs(d);
        if(overlap<=0) return false;
        if(overlap<depth) { depth=overlap; normal=n*(d<0 ? -1.f : 1.f); }
        return true;
    };
    for(int i=0;i<s.axes.size();++i)
        if(!test(a.axes[i]) || !test(b.axes[i])) return 0;
    for(int i=0;i<s.edges.size();++i)
        for(int j=0;j<s.edges.size();++j)
            if(!test(cross(a.edges[i],b.edges[j]))) return 0;
    a.p=a.p+normal*(depth*.5f);
    b.p=b.p-normal*(depth*.5f);
    V contact=(a.p+a.support(s,normal*(-1.f))+b.p+b.support(s,normal))*.5f;
    return resolve(a,&b,normal,contact-a.p,contact-b.p,.57f);
}
inline vector<Toss> simulate(const vector<unsigned> &seeds, bool path, const vector<int> &ids,bool wide=false) {
    const Solid &s=path ? ico : cube;
    bool row=wide || path;
    vector<Toss> out(seeds.size());
    vector<Body> bodies(ids.size());
    float scale=trayScale(seeds.size());
    float width=row ? max(1.7f,.96f*ids.size()) : 296/scale;
    float height=row ? 1.04f : 250/scale;
    int cols=row ? ids.size() : int(ceil(sqrtf(float(ids.size()))));
    for(int j=0;j<ids.size();++j) {
        Body &a=bodies[j];
        mt19937 rng(seeds[ids[j]]);
        auto f=[&]{return float(rng()>>8)/16777216;};
        float u=f(), alpha=f()*2*PI, beta=f()*2*PI;
        a.q={sqrtf(u)*sinf(alpha),sqrtf(u)*cosf(alpha),sqrtf(1-u)*sinf(beta),sqrtf(1-u)*cosf(beta)};
        a.invI=path ? 7.24f : 6.f;
        a.w={38*f()-19,38*f()-19,24*f()-12};
        float x=(j%cols-(cols-1)*.5f)*(row ? 1.85f : 1.77f);
        a.p={x, row ? 0.f : (j/cols-(int(ids.size()-1)/cols)*.5f)*1.77f, 2.35f+1.3f*f()};
        a.v={-x*1.8f+16*f()-8, (row ? 4.f : 16.f)*(f()-.5f),4*f()-2};
    }
    constexpr float dt=1.f/216;
    for(int frame=0;frame<=144;++frame) {
        for(int sub=0;sub<3;++sub) {
            for(auto &a:bodies) {
                a.v.z-=32*dt;
                a.p=a.p+a.v*dt;
                float speed=Vector3Length(a.w);
                if(speed>.0001f)
                    a.q=QuaternionNormalize(QuaternionMultiply(QuaternionFromAxisAngle(a.w,speed*dt),a.q));
                a.rotate(s);
            }
            for(int pass=0;pass<2;++pass)
                for(int i=0;i<ids.size();++i) {
                    auto &a=bodies[i];
                    auto &track=out[ids[i]];
                    for(int j=i+1;j<ids.size();++j)
                        track.pairImpulse[frame]+=collide(s,a,bodies[j]);
                    auto plane=[&](V n,float offset) {
                        V arm=a.support(s,n*(-1.f));
                        float gap=dot(a.p+arm,n)+offset;
                        if(gap>=0) return;
                        a.p=a.p-n*gap;
                        float impact=resolve(a,nullptr,n,arm,{},n.z ? .42f : .65f);
                        if(n.z) {
                            track.floorImpulse[frame]+=impact;
                            a.w=a.w*.967f;
                            a.v.x*=.987f; a.v.y*=.987f;
                        } else track.wallImpulse[frame]+=impact;
                    };
                    plane({1,0,0},width); plane({-1,0,0},width);
                    plane({0,1,0},height); plane({0,-1,0},height);
                    plane({0,0,1},0);
                }
        }
        for(int i=0;i<ids.size();++i) {
            auto &a=bodies[i];
            auto &t=out[ids[i]];
            t.frames[frame]=a.q;
            t.centers[frame]=a.p;
            float gap=a.p.z+a.support(s,{0,0,-1}).z;
            t.lift[frame]=gap<.002f ? 0 : min(1.f,gap/3);
        }
    }
    for(int id:ids) {
        auto &t=out[id];
        Q q=t.frames.back();
        t.face=s.top(q);
        V n=Vector3RotateByQuaternion(s.normals[t.face-1],q);
        Q flat=QuaternionMultiply(QuaternionFromVector3ToVector3(n,{0,0,1}),q);
        for(int j=1;j<=12;++j) t.frames[132+j]=QuaternionSlerp(t.frames[132],flat,j/12.f);
    }
    return out;
}
}
inline Toss::Toss(unsigned seed, bool path) {
    *this=rigid::simulate({seed},path,{0}).front();
}

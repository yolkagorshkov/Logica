#pragma once

#include "Core/Architecture/MathTypes.hpp"
#include <cmath>
#include <algorithm>

class Camera { // все углы в радианах
private:
    vec3f _position{0.f, 0.f, 0.f};
    vec3f _prevPosition{0.f, 0.f, 0.f};
    float _yaw = 0.f;  
    float _pitch = 0.f; 

    float _fov = 1.22173f; // ~70 градусов
    float _focalLength = 1.42815f;

    vec3f _forward{0.f, 0.f, 0.f};
    vec3f _right{0.f, 0.f, 0.f};
    vec3f _up{0.f, 0.f, 0.f};

    float32_t _speed = 7.f;
    float32_t _sensitivity = 0.0015f;

    void _updateVectors() {
        const float sinY = std::sin(_yaw);
        const float cosY = std::cos(_yaw);
        const float sinP = std::sin(_pitch);
        const float cosP = std::cos(_pitch);

        _forward = vec3f(-sinY * cosP, cosY * cosP, sinP);
        _right   = vec3f(cosY, sinY, 0.0f);
        _up      = vec3f(sinY * sinP, -cosY * sinP, cosP);
    }

    void _move(vec3f dir, float32_t dt) {
        _position += dir * _speed * dt;
    }


public:
    Camera(vec3f startPos = {0.f, 0.f, 0.f}) : _position(startPos) {
        _updateVectors();
    }

    void setPrevPos() {
        _prevPosition = _position;
    }

    vec3f getInterpolatedPos(float alpha) const {
        return _prevPosition + (_position - _prevPosition) * alpha;
    }

    void setFov(float fovRadians) {
        _fov = fovRadians;
        _focalLength = 1.0f / std::tan(_fov * 0.5f);
    }

    float32_t getFocalLength() const { return _focalLength; }

    void rotate(float32_t deltaYaw, float32_t deltaPitch) {
        _yaw += deltaYaw;
        // Ограниение тангажа, чтобы камеру не переворачивало в зените
        constexpr float maxPitch = 1.5533f;
        _pitch = std::clamp(_pitch + deltaPitch, -maxPitch, maxPitch);
        _updateVectors();
    }

    void updateMovement(vec3f pressedKeys, float32_t dt) {
        setPrevPos();
        vec3f prevPosition = getPos();
        vec3f zeroZ = vec3f(getForward().x, getForward().y, 0).normalize();
        vec3f horizontal = (zeroZ * pressedKeys.y + getRight() * pressedKeys.x).normalize();
        _move(horizontal + vec3f(0, 0, pressedKeys.z), dt);
    }

    const vec3f& getPos()            const { return _position; }
    const vec3f& getForward()        const { return _forward; }
    const vec3f& getRight()          const { return _right; }
    const vec3f& getUp()             const { return _up; }
    const float32_t getSensetivity() const { return _sensitivity; }
    const float32_t getSpeed()       const { return _speed; }
};
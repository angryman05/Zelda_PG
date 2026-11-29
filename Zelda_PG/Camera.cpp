#include "Camera.hpp"

namespace gps {

    //Camera constructor
    Camera::Camera(glm::vec3 cameraPosition, glm::vec3 cameraTarget, glm::vec3 cameraUp) {
        //TODO
        this->cameraPosition = cameraPosition;
        this->cameraTarget = cameraTarget;
        this->cameraUpDirection = cameraUp;
        this->cameraFrontDirection = glm::normalize(cameraTarget - cameraPosition);
        this->cameraRightDirection = glm::normalize(glm::cross(cameraFrontDirection, cameraUp));
    }

    //return the view matrix, using the glm::lookAt() function
    glm::mat4 Camera::getViewMatrix() {
        //TODO

        return glm::lookAt(cameraPosition, cameraTarget, this->cameraUpDirection);
    }

    //update the camera internal parameters following a camera move event
    void Camera::move(MOVE_DIRECTION direction, float speed) {
        glm::vec3 offset(0.0f);
        switch (direction) {
        case MOVE_FORWARD:  offset =  cameraFrontDirection * speed; break;
        case MOVE_BACKWARD: offset = -cameraFrontDirection * speed; break;
        case MOVE_RIGHT:    offset =  cameraRightDirection * speed; break;
        case MOVE_LEFT:     offset = -cameraRightDirection * speed; break;
        case MOVE_UP:       offset =  cameraUpDirection * speed; break;   // world up (0,1,0)
        case MOVE_DOWN:     offset = -cameraUpDirection * speed; break;
        }
        cameraPosition += offset;
        cameraTarget += offset;
    }

    //update the camera internal parameters following a camera rotate event
    //yaw - camera rotation around the y axis
    //pitch - camera rotation around the x axis
    void Camera::rotate(float pitch, float yaw) {
        // pitch and yaw are absolute angles, in degrees
        glm::vec3 front;
        front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
        front.y = sin(glm::radians(pitch));
        front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));

        cameraFrontDirection = glm::normalize(front);
        cameraRightDirection = glm::normalize(glm::cross(cameraFrontDirection, cameraUpDirection));
        cameraTarget = cameraPosition + cameraFrontDirection;
    }

    glm::vec3 Camera::getPosition() {
        return cameraPosition;
    }

    void Camera::setPosition(glm::vec3 position) {
        // the target moves together with the position, so the direction stays the same
        glm::vec3 offset = position - cameraPosition;
        cameraPosition += offset;
        cameraTarget += offset;
    }
}

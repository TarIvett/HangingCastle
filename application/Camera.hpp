#ifndef Camera_hpp
#define Camera_hpp

#include <glm/glm.hpp>
#include <glm/gtx/transform.hpp>

namespace gps {

    enum MOVE_DIRECTION { MOVE_FORWARD, MOVE_BACKWARD, MOVE_RIGHT, MOVE_LEFT };

    class Camera {

    public:
        //Camera constructor
        Camera(glm::vec3 cameraPosition, glm::vec3 cameraTarget, glm::vec3 cameraUp);
        //return the view matrix, using the glm::lookAt() function
        glm::mat4 getViewMatrix();
        //update the camera internal parameters following a camera move event
        void move(MOVE_DIRECTION direction, float speed);
        //update the camera internal parameters following a camera rotate event
        //yaw - camera rotation around the y axis
        //pitch - camera rotation around the x axis
        void rotate(float pitch, float yaw);

		//for camera animation along a path
        void animateAlongPath(glm::vec3 newPosition, glm::vec3 lookAtTarget);
        void setPosition(glm::vec3 newPosition);
        void lookAt(glm::vec3 target);
        glm::vec3 getPosition() const;
        glm::vec3 getFrontDirection() const;

    private:
        glm::vec3 cameraPosition; //C
        glm::vec3 cameraTarget; //l
        glm::vec3 wordUp; //u'
        glm::vec3 cameraFrontDirection; //v
        glm::vec3 cameraRightDirection; //r
        glm::vec3 cameraUpDirection; //u
    };
}

#endif /* Camera_hpp */

#include "ecs/components/ColliderComponent.h"

#include "SFML/Graphics/CircleShape.hpp"
#include "SFML/System/Angle.hpp"
#include "box2d/box2d.h"
#include "box2d/math_functions.h"
#include "ecs/Entity.h"
#include "ecs/components/TransformComponent.h"
#include "memory/Memory.h"
#include "physic/PhysicsOwner.h"

namespace LowEngine::ECS {
    ColliderComponent::~ColliderComponent() {
        if (B2_IS_NON_NULL(_bodyId) && b2Body_IsValid(_bodyId)) {
            b2DestroyBody(_bodyId);
            _bodyId = b2_nullBodyId;
            _shapeId = b2_nullShapeId;
        }
    }

    void ColliderComponent::Initialize() {
        if (CreateBody()) {
            if (!RebuildShape()) { _log->error("Collider Component initialization filed!"); }
        }
        else { _log->error("Collider Component initialization filed!"); }
    }

    void ColliderComponent::Update(float deltaTime) {
        if (!b2Body_IsValid(_bodyId)) {
            return; // skip if no body is assigned
        }

        if (_type == ColliderType::Dynamic) {
            auto transform = _memory->GetComponent<TransformComponent>(EntityId);

            b2Vec2 currentPos = b2Body_GetPosition(_bodyId);
            b2Rot currentRot = b2Body_GetRotation(_bodyId);

            transform->Position = {currentPos.x, currentPos.y};
            transform->Rotation = sf::radians(b2Rot_GetAngle(currentRot));
        }

        if (DrawCollisionOverlay) {
            auto position = b2Body_GetPosition(_bodyId);
            auto rotation = b2Body_GetRotation(_bodyId);
            auto angleRad = b2Rot_GetAngle(rotation);

            _renderTexture.clear(sf::Color::Transparent);

            sf::Vector2f center(_renderTexture.getSize().x * 0.5f, _renderTexture.getSize().y * 0.5f);

            auto shapeCount = b2Body_GetShapeCount(_bodyId);
            std::vector<b2ShapeId> shapes(shapeCount);
            b2Body_GetShapes(_bodyId, shapes.data(), shapeCount);

            for (auto shapeId : shapes) {
                auto shapeType = b2Shape_GetType(shapeId);
                switch (shapeType) {
                case b2_circleShape:
                    {
                        auto circle = b2Shape_GetCircle(shapeId);

                        sf::CircleShape debugCircle(circle.radius);
                        debugCircle.setOutlineThickness(0.0f);

                        debugCircle.setOrigin({circle.radius, circle.radius});
                        debugCircle.setPosition({circle.center.x + center.x, circle.center.y + center.y});
                        debugCircle.setRadius(circle.radius);

                        debugCircle.setOutlineThickness(1.0f);
                        debugCircle.setOutlineColor(sf::Color::Green);
                        debugCircle.setFillColor(sf::Color(0, 255, 0, 128)); // semi-transparent green

                        _renderTexture.draw(debugCircle);
                    }
                    break;
                case b2_capsuleShape:
                    break;
                case b2_segmentShape:
                    break;
                case b2_polygonShape:
                    {
                        auto polygon = b2Shape_GetPolygon(shapeId);

                        sf::ConvexShape debugShape;
                        debugShape.setPointCount(polygon.count);
                        debugShape.setOutlineThickness(0.0f); // disable outline for now, as it can cause calculation
                        // errors while shape is being constructed.

                        for (int i = 0; i < polygon.count; i++) {
                            // center shape around texture's center
                            float x = polygon.vertices[i].x + center.x;
                            float y = polygon.vertices[i].y + center.y;

                            debugShape.setPoint(i, sf::Vector2f(x, y));
                        }

                        debugShape.setOutlineThickness(1.0f); // re-enable outline
                        debugShape.setOutlineColor(sf::Color::Green);
                        debugShape.setFillColor(sf::Color(0, 255, 0, 128)); // semi-transparent green

                        _renderTexture.draw(debugShape);
                    }
                    break;
                case b2_chainSegmentShape:
                    break;
                case b2_shapeTypeCount:
                    break;
                }
            }

            _renderTexture.display();

            _sprite.setTexture(_renderTexture.getTexture(), true);
            _sprite.setOrigin({center.x, center.y});

            _sprite.setPosition({position.x, position.y});
            _sprite.setRotation(sf::radians(angleRad));
        }
    }

    void ColliderComponent::FixedUpdate(float fixedDeltaTime) {
        if (!b2Body_IsValid(_bodyId)) {
            return; // skip if no body is assigned
        }

        if (_type == ColliderType::Kinematic) {
            auto transform = _memory->GetComponent<TransformComponent>(EntityId);

            b2Vec2 currentPos = b2Body_GetPosition(_bodyId);
            b2Rot currentRot = b2Body_GetRotation(_bodyId);
            float currentAng = b2Rot_GetAngle(currentRot);

            b2Vec2 targetPos = {transform->Position.x, transform->Position.y};
            b2Rot targetRot = b2MakeRot(transform->Rotation.asRadians());
            float targetAng = b2Rot_GetAngle(targetRot);

            float dx = targetPos.x - currentPos.x;
            float dy = targetPos.y - currentPos.y;
            float distance2 = dx * dx + dy * dy;

            float dAng = fabsf(shortestAngleDiff(currentAng, targetAng));

            if (distance2 <= _snapLinear2 && dAng <= _snapAngular) {
                // close enough - snap transforms to avoid jiggle
                b2Body_SetTransform(_bodyId, targetPos, targetRot);
                b2Body_SetLinearVelocity(_bodyId, b2Vec2_zero);
                b2Body_SetAngularVelocity(_bodyId, 0.0f);
            }
            else if (distance2 >= _teleportLinear2) {
                // large jump - ignore collision on the way
                b2Body_SetTransform(_bodyId, targetPos, targetRot);
                b2Body_SetLinearVelocity(_bodyId, b2Vec2_zero);
                b2Body_SetAngularVelocity(_bodyId, 0.0f);
            }
            else {
                // normal case - set velocity to detect collision on the way
                b2Body_SetTargetTransform(_bodyId, {targetPos, targetRot}, fixedDeltaTime, true);
            }
        }
    }

    void ColliderComponent::Draw(/* out */ std::vector<SceneDrawable>& drawables) {
        if (DrawCollisionOverlay && B2_IS_NON_NULL(_bodyId)) { drawables.emplace_back(_sprite); }
    }

    nlohmann::ordered_json ColliderComponent::SerializeToJSON() {
        nlohmann::ordered_json json = IComponent::SerializeToJSON();
        json["ColliderType"] = _type;
        json["Shape"] = _shape;
        json["Size"] = {{"x", _size.x}, {"y", _size.y}};
        json["IsSensor"] = _isSensor;
        json["DrawCollisionOverlay"] = DrawCollisionOverlay;
        return json;
    }

    bool ColliderComponent::DeserializeFromJSON(const nlohmann::ordered_json& jsonData) {
        if (!IComponent::DeserializeFromJSON(jsonData)) {
            _log->error("ColliderComponent deserialization failed: base component data "
                        "not set.");
            return false;
        }

        if (jsonData.contains("ColliderType")) { SetType(jsonData["ColliderType"].get<ColliderType>()); }
        else {
            _log->error("ColliderComponent deserialization failed: 'ColliderType' "
                        "field missing.");
            return false;
        }

        if (jsonData.contains("Shape")) { _shape = jsonData["Shape"].get<ColliderShape>(); }
        else {
            _log->error("ColliderComponent deserialization failed: 'Shape' field missing.");
            return false;
        }

        if (jsonData.contains("Size")) {
            auto sizeJson = jsonData["Size"];
            if (sizeJson.contains("x")) { _size.x = sizeJson["x"].get<float>(); }
            else {
                _log->error("TransformComponent deserialization failed: 'Size.x' field "
                            "is missing.");
                return false;
            }
            if (sizeJson.contains("y")) { _size.y = sizeJson["y"].get<float>(); }
            else {
                _log->error("TransformComponent deserialization failed: 'Size.y' field "
                            "is missing.");
                return false;
            }
        }
        else {
            _log->error("TransformComponent deserialization failed: 'Size' field is missing.");
            return false;
        }

        if (jsonData.contains("IsSensor")) { _isSensor = jsonData["IsSensor"].get<bool>(); }
        else {
            _log->error("ColliderComponent deserialization failed: 'IsSensor' field missing.");
            return false;
        }

        if (jsonData.contains("DrawCollisionOverlay")) {
            DrawCollisionOverlay = jsonData["DrawCollisionOverlay"].get<bool>();
        }
        else {
            _log->error("ColliderComponent deserialization failed: "
                        "'DrawCollisionOverlay' field missing.");
            return false;
        }

        return RebuildShape();
    }

    ColliderType ColliderComponent::GetType() { return _type; }

    void ColliderComponent::SetType(ColliderType type) {
        _type = type;

        if (B2_IS_NON_NULL(_bodyId) && b2Body_IsValid(_bodyId)) {
            switch (_type) {
            case ColliderType::Static:
                b2Body_SetType(_bodyId, b2BodyType::b2_staticBody);
                break;
            case ColliderType::Dynamic:
                b2Body_SetType(_bodyId, b2BodyType::b2_dynamicBody);
                break;
            case ColliderType::Kinematic:
                b2Body_SetType(_bodyId, b2BodyType::b2_kinematicBody);
                break;
            }
        }
    }

    void ColliderComponent::SetBox(float width, float height) {
        _shape = ColliderShape::Box;
        _size = {width, height};
        RebuildShape();
    }

    void ColliderComponent::SetCircle(float radius) {
        _shape = ColliderShape::Circle;
        _size = {radius * 2, radius * 2};
        RebuildShape();
    }

    ColliderShape ColliderComponent::GetShape() { return _shape; }

    sf::Vector2f ColliderComponent::GetSize() { return _size; }

    bool ColliderComponent::IsSensor() { return _isSensor; }

    void ColliderComponent::SetSensor(bool isSensor) {
        if (_isSensor == isSensor) { return; }

        _isSensor = isSensor;

        if (b2Body_IsValid(_bodyId)) { RebuildShape(); }
    }

    bool ColliderComponent::IsHitEventEnabled() { return _isHitEventEnabled; }

    void ColliderComponent::SetHitEventEnabled(bool isHit) {
        if (_isHitEventEnabled == isHit) { return; }

        _isHitEventEnabled = isHit;

        if (b2Body_IsValid(_bodyId)) { b2Body_EnableHitEvents(_bodyId, isHit); }
    }

    sf::Vector2f ColliderComponent::GetPosition() {
        if (!b2Body_IsValid(_bodyId)) {
            _log->error("ERROR: ColliderComponent::GetPosition -> trying to retrieve "
                        "Position from invalid body. Returned Zero vector.");
            return {0.0f, 0.0f};
        }

        auto pos = b2Body_GetPosition(_bodyId);
        return {pos.x, pos.y};
    }

    sf::Angle ColliderComponent::GetRotation() {
        if (!b2Body_IsValid(_bodyId)) {
            _log->error("ERROR: ColliderComponent::GetRotation -> trying to retrieve "
                        "Rotation from invalid body. Returned Zero rotator.");
            return {};
        }

        auto rot = b2Body_GetRotation(_bodyId);
        return sf::radians(b2Rot_GetAngle(rot));
    }

    sf::Vector2f ColliderComponent::GetLinearVelocity() {
        if (!b2Body_IsValid(_bodyId)) {
            _log->error("ERROR: ColliderComponent::GetLinearVelocity -> trying to retrieve "
                        "Linear Velocity from invalid body. Returned Zero vector.");
            return {};
        }

        auto vel = b2Body_GetLinearVelocity(_bodyId);
        return {vel.x, vel.y};
    }

    void ColliderComponent::SetLinearVelocity(sf::Vector2f velocity) {
        if (!b2Body_IsValid(_bodyId)) {
            _log->error("ERROR: ColliderComponent::SetLinearVelocity -> trying to set "
                        "Linear Velocity from invalid body.");
            return;
        }

        b2Body_SetLinearVelocity(_bodyId, b2Vec2(velocity.x, velocity.y));
    }

    void ColliderComponent::ApplyImpulse(sf::Vector2f impulse) {
        if (!b2Body_IsValid(_bodyId)) {
            _log->error("ERROR: ColliderComponent::ApplyImpulse -> trying to apply "
                        "Linear Impulse to invalid body.");
            return;
        }

        if (_type != ColliderType::Dynamic) {
            _log->error("ERROR: ColliderComponent::ApplyImpulse -> trying to apply "
                        "Linear Impulse to non-dynamic body.");
            return;
        }

        b2Body_ApplyLinearImpulseToCenter(_bodyId, b2Vec2(impulse.x, impulse.y), true);
    }

    bool ColliderComponent::HasBody() { return B2_IS_NON_NULL(_bodyId); }

    b2BodyId ColliderComponent::GetBodyId() { return _bodyId; }

    b2ShapeId ColliderComponent::GetShapeId() { return _shapeId; }

    void ColliderComponent::CopyColliderToB2World(b2WorldId worldId) {
        if (!b2World_IsValid(worldId)) {
            _log->error("ColliderComponent::CopyColliderToB2World failed: target world "
                        "is invalid.");
            return;
        }

        const b2BodyId sourceBodyId = _bodyId;
        const b2ShapeId sourceShapeId = _shapeId;

        if (B2_IS_NULL(sourceBodyId) || !b2Body_IsValid(sourceBodyId)) {
            _bodyId = b2_nullBodyId;
            _shapeId = b2_nullShapeId;
            return;
        }

        // build body definition from source body runtime state
        b2BodyDef bodyDef = b2DefaultBodyDef();
        bodyDef.type = b2Body_GetType(sourceBodyId);
        bodyDef.position = b2Body_GetPosition(sourceBodyId);
        bodyDef.rotation = b2Body_GetRotation(sourceBodyId);
        bodyDef.linearVelocity = b2Body_GetLinearVelocity(sourceBodyId);
        bodyDef.angularVelocity = b2Body_GetAngularVelocity(sourceBodyId);
        bodyDef.linearDamping = b2Body_GetLinearDamping(sourceBodyId);
        bodyDef.angularDamping = b2Body_GetAngularDamping(sourceBodyId);
        bodyDef.gravityScale = b2Body_GetGravityScale(sourceBodyId);
        bodyDef.sleepThreshold = b2Body_GetSleepThreshold(sourceBodyId);
        bodyDef.enableSleep = b2Body_IsSleepEnabled(sourceBodyId);
        bodyDef.isAwake = b2Body_IsAwake(sourceBodyId);
        bodyDef.isBullet = b2Body_IsBullet(sourceBodyId);
        bodyDef.isEnabled = b2Body_IsEnabled(sourceBodyId);
        bodyDef.motionLocks = b2Body_GetMotionLocks(sourceBodyId);
        bodyDef.userData = b2Body_GetUserData(sourceBodyId);

        const char* sourceName = b2Body_GetName(sourceBodyId);
        if (sourceName != nullptr && sourceName[0] != '\0') { bodyDef.name = sourceName; }

        _bodyId = b2CreateBody(worldId, &bodyDef);
        if (B2_IS_NULL(_bodyId) || !b2Body_IsValid(_bodyId)) {
            _log->error("ColliderComponent::CopyColliderToB2World failed: body "
                        "creation failed.");
            _bodyId = b2_nullBodyId;
            _shapeId = b2_nullShapeId;
            return;
        }

        // Keep component enum aligned with copied Box2D type
        switch (bodyDef.type) {
        case b2BodyType::b2_staticBody:
            _type = ColliderType::Static;
            break;
        case b2BodyType::b2_dynamicBody:
            _type = ColliderType::Dynamic;
            break;
        case b2BodyType::b2_kinematicBody:
        default:
            _type = ColliderType::Kinematic;
            break;
        }

        // Resolve source shape id (fallback: first shape on body)
        b2ShapeId shapeToCopy = sourceShapeId;
        if (B2_IS_NULL(shapeToCopy) || !b2Shape_IsValid(shapeToCopy)) {
            const int shapeCount = b2Body_GetShapeCount(sourceBodyId);
            if (shapeCount > 0) {
                std::vector<b2ShapeId> shapeIds(shapeCount);
                const int copied = b2Body_GetShapes(sourceBodyId, shapeIds.data(), shapeCount);
                if (copied > 0) { shapeToCopy = shapeIds[0]; }
            }
        }

        if (B2_IS_NULL(shapeToCopy) || !b2Shape_IsValid(shapeToCopy)) {
            _log->warn("ColliderComponent::CopyColliderToB2World: source body has no "
                       "valid shape.");
            _shapeId = b2_nullShapeId;
            return;
        }

        // Build shape definition from source shape runtime state
        b2ShapeDef shapeDef = b2DefaultShapeDef();
        shapeDef.userData = b2Shape_GetUserData(shapeToCopy);
        shapeDef.material = b2Shape_GetSurfaceMaterial(shapeToCopy);
        shapeDef.density = b2Shape_GetDensity(shapeToCopy);
        shapeDef.filter = b2Shape_GetFilter(shapeToCopy);
        shapeDef.isSensor = b2Shape_IsSensor(shapeToCopy);
        shapeDef.enableSensorEvents = b2Shape_AreSensorEventsEnabled(shapeToCopy);
        shapeDef.enableContactEvents = b2Shape_AreContactEventsEnabled(shapeToCopy);
        shapeDef.enablePreSolveEvents = b2Shape_ArePreSolveEventsEnabled(shapeToCopy);
        shapeDef.enableHitEvents = b2Shape_AreHitEventsEnabled(shapeToCopy);

        switch (b2Shape_GetType(shapeToCopy)) {
        case b2ShapeType::b2_circleShape:
            {
                const b2Circle circle = b2Shape_GetCircle(shapeToCopy);
                _shapeId = b2CreateCircleShape(_bodyId, &shapeDef, &circle);
                break;
            }
        case b2ShapeType::b2_capsuleShape:
            {
                const b2Capsule capsule = b2Shape_GetCapsule(shapeToCopy);
                _shapeId = b2CreateCapsuleShape(_bodyId, &shapeDef, &capsule);
                break;
            }
        case b2ShapeType::b2_segmentShape:
            {
                const b2Segment segment = b2Shape_GetSegment(shapeToCopy);
                _shapeId = b2CreateSegmentShape(_bodyId, &shapeDef, &segment);
                break;
            }
        case b2ShapeType::b2_polygonShape:
            {
                const b2Polygon polygon = b2Shape_GetPolygon(shapeToCopy);
                _shapeId = b2CreatePolygonShape(_bodyId, &shapeDef, &polygon);
                break;
            }
        default:
            _log->error("ColliderComponent::CopyColliderToB2World failed: unsupported "
                        "shape type {}.",
                        static_cast<int>(b2Shape_GetType(shapeToCopy)));
            _shapeId = b2_nullShapeId;
            break;
        }
    }

    bool ColliderComponent::CreateBody() {
        if (B2_IS_NON_NULL(_bodyId)) {
            _log->error("ColliderComponent::CreateBody() called, but body already exists.");
            return false;
        }

        if (!b2World_IsValid(_memory->Box2dWorldId)) {
            _log->error("ColliderComponent::CreateBody() failed: Memory has no world.");
            return false;
        }

        auto transform = _memory->GetComponent<TransformComponent>(EntityId);

        b2BodyDef bodyDef = b2DefaultBodyDef();
        bodyDef.name = _memory->GetEntity<Entity>(EntityId)->Name.c_str();
        bodyDef.userData = Physic::EncodeOwner({.Kind = Physic::PhysicsOwnerKind::Entity, .Index = EntityId});

        switch (_type) {
        case ColliderType::Static:
            bodyDef.type = b2BodyType::b2_staticBody;
            break;
        case ColliderType::Dynamic:
            bodyDef.type = b2BodyType::b2_dynamicBody;
            break;
        case ColliderType::Kinematic:
            bodyDef.type = b2BodyType::b2_kinematicBody;
            break;
        }

        bodyDef.position = b2Vec2(transform->Position.x, transform->Position.y);
        bodyDef.rotation = b2MakeRot(transform->Rotation.asRadians());

        _bodyId = b2CreateBody(_memory->Box2dWorldId, &bodyDef);

        return B2_IS_NON_NULL(_bodyId);
    }

    bool ColliderComponent::RebuildShape() {
        if (_size.x <= 0.0f || _size.y <= 0.0f) {
            _log->error("ColliderComponent::RebuildShape() failed: invalid size {}x{}.", _size.x, _size.y);
            return false;
        }

        if (B2_IS_NULL(_bodyId) || !b2Body_IsValid(_bodyId)) {
            _log->error("ColliderComponent::RebuildShape() called, but body does not exists.");
            return false;
        }

        if (B2_IS_NON_NULL(_shapeId) && b2Shape_IsValid(_shapeId)) {
            b2DestroyShape(_shapeId, true);
            _shapeId = b2_nullShapeId;
        }

        auto shapeDef = b2DefaultShapeDef();

        if (_isSensor) {
            shapeDef.isSensor = true;
            shapeDef.enableSensorEvents = true;
        }
        else {
            shapeDef.isSensor = false;
            shapeDef.enableContactEvents = true;
            shapeDef.enableSensorEvents = true;
        }

        shapeDef.enableHitEvents = _isHitEventEnabled;

        shapeDef.userData = b2Body_GetUserData(_bodyId);

        switch (_shape) {
        case ColliderShape::Box:
            {
                b2Polygon box = b2MakeBox(_size.x / 2, _size.y / 2);
                _shapeId = b2CreatePolygonShape(_bodyId, &shapeDef, &box);
            }
            break;
        case ColliderShape::Circle:
            {
                b2Circle circle{.center = {0.0f, 0.0f}, .radius = _size.x / 2};
                _shapeId = b2CreateCircleShape(_bodyId, &shapeDef, &circle);
            }
            break;
        }

        return B2_IS_NON_NULL(_shapeId);
    }

    float ColliderComponent::shortestAngleDiff(float a, float b) {
        float d = b - a;
        while (d > B2_PI) {
            d -= 2.0f * B2_PI;
        }
        while (d < -B2_PI) {
            d += 2.0f * B2_PI;
        }
        return d;
    }
} // namespace LowEngine::ECS

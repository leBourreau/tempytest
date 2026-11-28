#include "Physics.h"

#include <Jolt/Jolt.h>

#include <Jolt/Core/Factory.h>
#include <Jolt/Core/JobSystemThreadPool.h>
#include <Jolt/Core/TempAllocator.h>
#include <Jolt/Physics/Body/BodyActivationListener.h>
#include <Jolt/Physics/Body/BodyCreationSettings.h>
#include <Jolt/Physics/Collision/Shape/BoxShape.h>
#include <Jolt/Physics/Collision/Shape/ConvexHullShape.h>
#include <Jolt/Physics/Collision/Shape/CylinderShape.h>
#include <Jolt/Physics/PhysicsSettings.h>
#include <Jolt/Physics/PhysicsSystem.h>
#include <Jolt/Physics/Vehicle/VehicleCollisionTester.h>
#include <Jolt/Physics/Vehicle/VehicleConstraint.h>
#include <Jolt/Physics/Vehicle/Wheel.h>
#include <Jolt/Physics/Vehicle/WheeledVehicleController.h>
#include <Jolt/RegisterTypes.h>
#include <Jolt/Core/StreamWrapper.h>
#include <Jolt/Physics/Collision/Shape/MeshShape.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <iostream>
#include <thread>
#include <fstream>

#include "inputs/InputHandler.h"

JPH_SUPPRESS_WARNINGS

using namespace JPH;

using namespace JPH::literals;

using namespace std;


namespace
{
	void TraceImpl(const char* inFMT, ...)
	{
		va_list list;
		va_start(list, inFMT);
		char buffer[1024];
		vsnprintf(buffer, sizeof(buffer), inFMT, list);
		va_end(list);

		std::cout << buffer << std::endl;
	}

#ifdef JPH_ENABLE_ASSERTS
	bool AssertFailedImpl(const char* inExpression, const char* inMessage, const char* inFile, JPH::uint inLine)
	{
		std::cout << inFile << ":" << inLine << ": (" << inExpression << ") " << (inMessage != nullptr ? inMessage : "") << std::endl;
		return true;
	}
#endif

	// ---------------------------------------------------------------
	// Couches de collision
	// ---------------------------------------------------------------
	namespace Layers
	{
		static constexpr JPH::ObjectLayer NON_MOVING = 0;
		static constexpr JPH::ObjectLayer MOVING = 1;
		static constexpr ObjectLayer SENSOR = 2;
		static constexpr ObjectLayer GHOST = 3;
		static constexpr ObjectLayer CHECKPOINT = 4;
		static constexpr ObjectLayer VEHICULE = 5;
		static constexpr ObjectLayer NUM_LAYERS = 6;
	}

	class ObjectLayerPairFilterImpl : public JPH::ObjectLayerPairFilter
	{
	public:
		bool ShouldCollide(JPH::ObjectLayer inObject1, JPH::ObjectLayer inObject2) const override
		{
			if(
				(inObject1 == Layers::SENSOR && inObject2 == Layers::GHOST) ||
				(inObject2 == Layers::SENSOR && inObject1 == Layers::GHOST))
			{
				return true;
			}

			if(
				(inObject1 == Layers::NON_MOVING && inObject2 == Layers::MOVING) ||
				(inObject2 == Layers::NON_MOVING && inObject1 == Layers::MOVING))
			{
				return true;
			}

			if(inObject1 == Layers::MOVING && inObject2 == Layers::MOVING)
				return true;

			if(
				(inObject1 == Layers::VEHICULE && inObject2 == Layers::CHECKPOINT) ||
				(inObject1 == Layers::CHECKPOINT && inObject2 == Layers::VEHICULE))
			{
				return true;
			}

			if(
				(inObject1 == Layers::VEHICULE && inObject2 == Layers::NON_MOVING) ||
				(inObject2 == Layers::VEHICULE && inObject1 == Layers::NON_MOVING) ||
				(inObject1 == Layers::VEHICULE && inObject2 == Layers::MOVING) ||
				(inObject2 == Layers::VEHICULE && inObject1 == Layers::MOVING))
			{
				return true;
			}

			return false;
		}
	};

	namespace BroadPhaseLayers
	{
		static constexpr JPH::BroadPhaseLayer NON_MOVING(0);
		static constexpr JPH::BroadPhaseLayer MOVING(1);
		static constexpr BroadPhaseLayer SENSOR(2);
		static constexpr BroadPhaseLayer GHOST(3);
		static constexpr BroadPhaseLayer CHECKPOINT(4);
		static constexpr BroadPhaseLayer VEHICULE(5);
		static constexpr uint NUM_LAYERS(6);
	}

	class BPLayerInterfaceImpl final : public JPH::BroadPhaseLayerInterface
	{
	public:
		BPLayerInterfaceImpl()
		{
			mObjectToBroadPhase[Layers::NON_MOVING] = BroadPhaseLayers::NON_MOVING;
			mObjectToBroadPhase[Layers::MOVING] = BroadPhaseLayers::MOVING;
			mObjectToBroadPhase[Layers::SENSOR] = BroadPhaseLayers::SENSOR;
			mObjectToBroadPhase[Layers::GHOST] = BroadPhaseLayers::GHOST;
			mObjectToBroadPhase[Layers::CHECKPOINT] = BroadPhaseLayers::CHECKPOINT;
			mObjectToBroadPhase[Layers::VEHICULE] = BroadPhaseLayers::VEHICULE;
		}

		JPH::uint GetNumBroadPhaseLayers() const override
		{
			return BroadPhaseLayers::NUM_LAYERS;
		}

		JPH::BroadPhaseLayer GetBroadPhaseLayer(JPH::ObjectLayer inLayer) const override
		{
			JPH_ASSERT(inLayer < Layers::NUM_LAYERS);
			return mObjectToBroadPhase[inLayer];
		}

#if defined(JPH_EXTERNAL_PROFILE) || defined(JPH_PROFILE_ENABLED)
		virtual const char* GetBroadPhaseLayerName(JPH::BroadPhaseLayer inLayer) const override
		{
			switch((BroadPhaseLayer::Type)inLayer)
			{
			case(BroadPhaseLayer::Type)BroadPhaseLayers::NON_MOVING:
				return "NON_MOVING";

			case(BroadPhaseLayer::Type)BroadPhaseLayers::MOVING:
				return "MOVING";

			case(BroadPhaseLayer::Type)BroadPhaseLayers::SENSOR:
				return "SENSOR";

			case(BroadPhaseLayer::Type)BroadPhaseLayers::GHOST:
				return "GHOST";

			case(BroadPhaseLayer::Type)BroadPhaseLayers::CHECKPOINT:
				return "CHECKPOINT";

			case(BroadPhaseLayer::Type)BroadPhaseLayers::VEHICULE:
				return "VEHICULE";

			default:
				JPH_ASSERT(false);
				return "INVALID";
			}
		}
#endif // JPH_EXTERNAL_PROFILE || JPH_PROFILE_ENABLED

	private:
		JPH::BroadPhaseLayer mObjectToBroadPhase[Layers::NUM_LAYERS];
	};

	class ObjectVsBroadPhaseLayerFilterImpl : public JPH::ObjectVsBroadPhaseLayerFilter
	{
	public:
		virtual bool ShouldCollide(ObjectLayer inLayer1, BroadPhaseLayer inLayer2) const override
		{
			switch(inLayer1)
			{
			case Layers::NON_MOVING:
				return inLayer2 == BroadPhaseLayers::MOVING || inLayer2 == BroadPhaseLayers::VEHICULE;

			case Layers::SENSOR:
				return inLayer2 == BroadPhaseLayers::MOVING;

			case Layers::MOVING:
				return true;

			case Layers::GHOST:
				return true;

			case Layers::VEHICULE:
				return inLayer2 == BroadPhaseLayers::NON_MOVING || inLayer2 == BroadPhaseLayers::MOVING || inLayer2 == BroadPhaseLayers::CHECKPOINT;

			case Layers::CHECKPOINT:
				return inLayer2 == BroadPhaseLayers::VEHICULE;

			default:
				JPH_ASSERT(false);
				return false;
			}
		}
	};

	// SERT À GÉRER LES COLLISIONS ET POUR AFFICHER DES MESSAGES (SUREMENT DANS UNE CONSOLE DE DEBUG PARAMÉTRÉE DANS GAME ENGINE)
	class MyContactListener : public ContactListener
	{
	public:
		std::vector<std::pair<BodyID, BodyID>> Passage_Checkpoint{};

		virtual ValidateResult OnContactValidate(const Body& inBody1, const Body& inBody2, RVec3Arg inBaseOffset, const CollideShapeResult& inCollisionResult) override
		{
			//cout << "Contact validate callback" << endl;

			return JPH::ValidateResult::AcceptAllContactsForThisBodyPair;
		}


		// Permet de détecter les collisions entre le Vehicule et les Checkpoints
		virtual void OnContactAdded(const Body& inBody1, const Body& inBody2, const ContactManifold& inManifold, ContactSettings& ioSettings) override
		{
			//cout << "A contact was added" << endl;

			if(inBody1.GetUserData() == 1 && inBody2.GetObjectLayer() == Layers::CHECKPOINT)
			{
				Passage_Checkpoint.push_back({inBody1.GetID(), inBody2.GetID()});
			}
			else if(inBody2.GetUserData() == 1 && inBody1.GetObjectLayer() == Layers::CHECKPOINT)
			{
				Passage_Checkpoint.push_back({inBody2.GetID(), inBody1.GetID()});
			}
		}

		virtual void OnContactPersisted(const Body& inBody1, const Body& inBody2, const ContactManifold& inManifold, ContactSettings& ioSettings) override
		{
			//cout << "A contact was persisted" << endl;
		}

		virtual void OnContactRemoved(const SubShapeIDPair& inSubShapePair) override
		{
			//cout << "A contact was removed" << endl;
		}
	};

	class MyBodyActivationListener : public BodyActivationListener
	{
	public:
		virtual void OnBodyActivated(const BodyID& inBodyID, uint64 inBodyUserData) override
		{
			//cout << "A body got activated" << endl;
		}

		virtual void OnBodyDeactivated(const BodyID& inBodyID, uint64 inBodyUserData) override
		{
			//cout << "A body went to sleep" << endl;
		}
	};


	// Limites du monde physique.
	// À augmenter si besoin.
	constexpr JPH::uint cMaxBodies = 4096;
	constexpr JPH::uint cNumBodyMutexes = 0; // 0 = valeur par défaut
	constexpr JPH::uint cMaxBodyPairs = 4096;
	constexpr JPH::uint cMaxContactConstraints = 4096;


	inline JPH::Vec3 ToJolt(const glm::vec3& v)
	{
		return JPH::Vec3(v.x, v.y, v.z);
	}

	inline glm::vec3 ToVulkan(const JPH::Vec3& v)
	{
		return {v[0], v[1], v[2]};
	}

	inline JPH::Quat ToJolt(const glm::quat& v)
	{
		return JPH::Quat(v.x, v.y, v.z, v.w);
	}

	inline glm::quat ToVulkan(const JPH::Quat& v)
	{
		return glm::quat(v.GetW(), v.GetX(), v.GetY(), v.GetZ());
	}
}


struct Physics::Impl
{
	Impl() :
		tempAllocator(10 * 1024 * 1024),
		jobSystem(JPH::cMaxPhysicsJobs, JPH::cMaxPhysicsBarriers, std::max(1, static_cast<int>(std::thread::hardware_concurrency()) - 1))
	{
		physicsSystem.Init(cMaxBodies, cNumBodyMutexes, cMaxBodyPairs, cMaxContactConstraints,
			broadPhaseLayerInterface, objectVsBroadPhaseLayerFilter, objectLayerPairFilter);

		physicsSystem.SetContactListener(&contactListener);
		physicsSystem.SetBodyActivationListener(&bodyActivationListener);
	}

	JPH::TempAllocatorImpl tempAllocator;
	JPH::JobSystemThreadPool jobSystem;

	// PhysicsSystem garde des références vers ces trois objets : ils doivent rester vivants.
	BPLayerInterfaceImpl broadPhaseLayerInterface;
	ObjectVsBroadPhaseLayerFilterImpl objectVsBroadPhaseLayerFilter;
	ObjectLayerPairFilterImpl objectLayerPairFilter;

	// Permet de gérer le vehicule
	BodyID car_body_id;
	VehicleConstraint* vehicle_constraint = nullptr;
	WheeledVehicleController* vehicle_controller = nullptr;

	// sens de la dernière commande d'accélération (+1 = avant, -1 = arrière) (permet de savoir si le véhicule est en train d'avancer ou de reculer)
	float previous_forward = 1.0f;

	MyBodyActivationListener bodyActivationListener;
	MyContactListener contactListener;

	JPH::PhysicsSystem physicsSystem;
};

Physics::Physics()
{
	// Doit être fait avant tout autre appel à Jolt
	JPH::RegisterDefaultAllocator();

	nb_checkpoint = 0;
	nb_checkpoint_atteint = 0;

	last_rotation_save = glm::identity<glm::quat>();

	JPH::Trace = TraceImpl;
	JPH_IF_ENABLE_ASSERTS(JPH::AssertFailed = AssertFailedImpl;)

	JPH::Factory::sInstance = new JPH::Factory();
	JPH::RegisterTypes();

	m_impl = std::make_unique<Impl>();
}

Physics::~Physics()
{
	m_impl.reset();

	JPH::UnregisterTypes();
	delete JPH::Factory::sInstance;
	JPH::Factory::sInstance = nullptr;
}

Physics::BodyHandle Physics::AddStaticBox(const glm::vec3& halfExtents, const glm::vec3& position)
{
	JPH::BodyInterface& bodyInterface = m_impl->physicsSystem.GetBodyInterface();

	JPH::BodyCreationSettings settings(
		new JPH::BoxShape(ToJolt(halfExtents)),
		JPH::RVec3(position.x, position.y, position.z),
		JPH::Quat::sIdentity(),
		JPH::EMotionType::Static,
		Layers::NON_MOVING);

	JPH::BodyID id = bodyInterface.CreateAndAddBody(settings, JPH::EActivation::Activate);
	return id.GetIndexAndSequenceNumber();
}

Physics::BodyHandle Physics::AddDynamicBox(const glm::vec3& halfExtents, const glm::vec3& position)
{
	JPH::BodyInterface& bodyInterface = m_impl->physicsSystem.GetBodyInterface();

	JPH::BodyCreationSettings settings(
		new JPH::BoxShape(ToJolt(halfExtents)),
		JPH::RVec3(position.x, position.y, position.z),
		JPH::Quat::sIdentity(),
		JPH::EMotionType::Dynamic,
		Layers::MOVING);

	JPH::BodyID id = bodyInterface.CreateAndAddBody(settings, JPH::EActivation::Activate);
	return id.GetIndexAndSequenceNumber();
}

Physics::BodyHandle Physics::AddGhostBox(const glm::vec3& halfExtents, const glm::vec3& position)
{
	JPH::BodyInterface& bodyInterface = m_impl->physicsSystem.GetBodyInterface();

	JPH::BodyCreationSettings settings(
		new JPH::BoxShape(ToJolt(halfExtents)),
		JPH::RVec3(position.x, position.y, position.z),
		JPH::Quat::sIdentity(),
		JPH::EMotionType::Static,
		Layers::GHOST);

	JPH::BodyID id = bodyInterface.CreateAndAddBody(settings, JPH::EActivation::Activate);
	return id.GetIndexAndSequenceNumber();
}


Physics::BodyHandle Physics::AddKart(const glm::vec3& position)
{

	JPH::BodyInterface& bodyInterface = m_impl->physicsSystem.GetBodyInterface();

	// Dimensions (en mètres). Avec Jolt, l'avant du véhicule est +Z et le haut est +Y.
	constexpr float half_vehicle_length = 0.4575f;
	constexpr float half_vehicle_width = 0.2325f;
	constexpr float half_vehicle_height = 0.4595f;
	constexpr float wheel_radius = 0.047f;
	constexpr float wheel_width = 0.025f;
	constexpr float suspension_min_length = 0.3f;
	constexpr float suspension_max_length = 0.5f;
	constexpr float max_steering_angle = DegreesToRadians(30.0f);

	constexpr float cart_engine_max_torque = 0.5f; // couple max du "moteur" (Nm)
	constexpr float cart_engine_inertia = 0.001f;  // inertie du moteur (kg.m²)
	constexpr float cart_gear_ratio = 3.0f;		   // vitesse max ~ 3 m/s
	constexpr float cart_wheel_inertia = 0.001f;   // inertie de chaque roue (kg.m²)
	constexpr float cart_brake_torque = 5.0f;	   // frein (Nm)
	constexpr float cart_hand_brake_torque = 5.0f; // frein à main (Nm)

	// Permet de représenter la hitbox de notre vehicule (sera gérée plus tard avec Shape::SaveBinaryState suivi de Shape::RestoreBinaryState pour tous nos objets aux formes non définies dans Jolt)
	const std::vector<Vec3> points{
		Vec3{-0.166f, 0.140f, 0.444f},
		Vec3{-0.228f, 0.111f, -0.292f},
		Vec3{-0.224f, 0.000f, -0.420f},
		Vec3{-0.148f, 0.000f, 0.302f},
		Vec3{-0.140f, 0.799f, 0.406f},
		Vec3{-0.232f, 0.919f, -0.472f},
		Vec3{-0.211f, 0.400f, -0.089f},
		Vec3{0.166f, 0.140f, 0.444f},
		Vec3{0.228f, 0.111f, -0.292f},
		Vec3{0.224f, 0.000f, -0.420f},
		Vec3{0.148f, 0.000f, 0.302f},
		Vec3{0.140f, 0.799f, 0.406f},
		Vec3{0.232f, 0.919f, -0.472f},
		Vec3{0.211f, 0.400f, -0.089f},
	};

	ConvexHullShapeSettings hull_shape_settings(points.data(), 14, cDefaultConvexRadius, nullptr);
	hull_shape_settings.SetDensity(30.0f);
	hull_shape_settings.SetEmbedded();

	ShapeSettings::ShapeResult hull_shape_result = hull_shape_settings.Create();
	ShapeRefC hull_shape = hull_shape_result.Get();

	BodyCreationSettings car_body_settings(hull_shape, ToJolt(position), Quat::sIdentity(), EMotionType::Dynamic, Layers::VEHICULE);

	// Empêche le véhicule de s'endormir
	car_body_settings.mAllowSleeping = false;

	// Permet de détecter les collisions
	car_body_settings.mUserData = 1;

	car_body_settings.mOverrideMassProperties = EOverrideMassProperties::CalculateInertia;
	car_body_settings.mMassPropertiesOverride.mMass = 30.0f;

	Body* car_body = bodyInterface.CreateBody(car_body_settings);
	bodyInterface.AddBody(car_body->GetID(), EActivation::Activate);
	m_impl->car_body_id = car_body->GetID();

	// Paramètres du constraint de véhicule
	VehicleConstraintSettings vehicle;
	vehicle.mMaxPitchRollAngle = DegreesToRadians(1.0f); // empêche la voiture de se retourner complètement

	// Roues : 1 = avant gauche, 2 = avant droite, 3 = arrière gauche, 4 = arrière droite
	WheelSettingsWV* w1 = new WheelSettingsWV;
	w1->mPosition = Vec3(0.57f * half_vehicle_width, (half_vehicle_height), half_vehicle_length - 3.8f * wheel_radius);
	w1->mMaxSteerAngle = max_steering_angle;
	w1->mMaxHandBrakeTorque = 0.0f; // pas de frein à main sur les roues avant

	WheelSettingsWV* w2 = new WheelSettingsWV;
	w2->mPosition = Vec3(0.57f * -half_vehicle_width, (half_vehicle_height), half_vehicle_length - 3.8f * wheel_radius);
	w2->mMaxSteerAngle = max_steering_angle;
	w2->mMaxHandBrakeTorque = 0.0f;

	WheelSettingsWV* w3 = new WheelSettingsWV;
	w3->mPosition = Vec3(0.88f * half_vehicle_width, (half_vehicle_height), -half_vehicle_length + 1.7f * wheel_radius);
	w3->mMaxSteerAngle = 0.0f; // roues arrière non directrices

	WheelSettingsWV* w4 = new WheelSettingsWV;
	w4->mPosition = Vec3(0.88f * -half_vehicle_width, (half_vehicle_height), -half_vehicle_length + 1.7f * wheel_radius);
	w4->mMaxSteerAngle = 0.0f;

	vehicle.mWheels = {w1, w2, w3, w4};

	for(WheelSettings* w : vehicle.mWheels)
	{
		w->mRadius = wheel_radius;
		w->mWidth = wheel_width;
		w->mSuspensionMinLength = suspension_min_length;
		w->mSuspensionMaxLength = suspension_max_length;
	}

	for(WheelSettingsWV* w : {w1, w2, w3, w4})
	{
		w->mInertia = cart_wheel_inertia;
		w->mMaxBrakeTorque = cart_brake_torque;
		if(w->mMaxHandBrakeTorque > 0.0f)
			w->mMaxHandBrakeTorque = cart_hand_brake_torque;
	}

	// Permet de controller le vehicule
	WheeledVehicleControllerSettings* controller = new WheeledVehicleControllerSettings;
	vehicle.mController = controller;

	controller->mEngine.mMaxTorque = cart_engine_max_torque;
	controller->mEngine.mInertia = cart_engine_inertia;
	controller->mTransmission.mGearRatios = {cart_gear_ratio};
	controller->mTransmission.mReverseGearRatios = {-cart_gear_ratio};

	// 2 différentiels (essieu avant + essieu arrière) = 4 roues motrices, le couple moteur est réparti 50/50
	controller->mDifferentials.resize(2);
	controller->mDifferentials[0].mLeftWheel = 0;
	controller->mDifferentials[0].mRightWheel = 1;
	controller->mDifferentials[0].mEngineTorqueRatio = 0.5f;
	controller->mDifferentials[1].mLeftWheel = 2;
	controller->mDifferentials[1].mRightWheel = 3;
	controller->mDifferentials[1].mEngineTorqueRatio = 0.5f;

	m_impl->vehicle_constraint = new VehicleConstraint(*car_body, vehicle);

	// Choix explicite du layers des roues pour détecter les collisions :
	// MOVING car collisionne avec les NON-MOVING et les MOVING mais pas le reste
	m_impl->vehicle_constraint->SetVehicleCollisionTester(new VehicleCollisionTesterRay(Layers::MOVING));

	m_impl->physicsSystem.AddConstraint(m_impl->vehicle_constraint);
	m_impl->physicsSystem.AddStepListener(m_impl->vehicle_constraint);

	m_impl->vehicle_controller = static_cast<WheeledVehicleController*>(m_impl->vehicle_constraint->GetController());

	last_position_save = ToVulkan(bodyInterface.GetPosition(m_impl->car_body_id));
	last_rotation_save = ToVulkan(bodyInterface.GetRotation(m_impl->car_body_id));
	last_linear_speed_save = ToVulkan(bodyInterface.GetLinearVelocity(m_impl->car_body_id));
	last_angular_speed_save = ToVulkan(bodyInterface.GetAngularVelocity(m_impl->car_body_id));

	return m_impl->car_body_id.GetIndexAndSequenceNumber();
}


Physics::BodyHandle Physics::AddCheckpoint(const float inHalfHeight, float inRadius, const glm::vec3& position)
{
	JPH::BodyInterface& bodyInterface = m_impl->physicsSystem.GetBodyInterface();

	JPH::BodyCreationSettings settings(
		new JPH::CylinderShape(inHalfHeight, inRadius),
		JPH::RVec3(position.x, position.y, position.z),
		JPH::Quat::sIdentity(),
		JPH::EMotionType::Static,
		Layers::CHECKPOINT);

	JPH::BodyID id = bodyInterface.CreateAndAddBody(settings, JPH::EActivation::Activate);

	bodyInterface.SetIsSensor(id, true);

	nb_checkpoint++;

	return id.GetIndexAndSequenceNumber();
}

Physics::BodyHandle Physics::LoadCheckpoint(const glm::vec3& position)
{
	JPH::BodyInterface& bodyInterface = m_impl->physicsSystem.GetBodyInterface();

	if(!checkpoint_already_loaded)
	{
		std::ifstream file("./assets/checkpoint.joltobj", std::ios::binary);

		StreamInWrapper instream(file);

		JPH::ShapeSettings::ShapeResult mesh_shape_result = JPH::Shape::sRestoreFromBinaryState(instream);

		if(mesh_shape_result.HasError())
		{
			return {};
		}

		checkpoint_shape = mesh_shape_result.Get();

		checkpoint_already_loaded = true;
	}

	BodyCreationSettings mesh_settings(checkpoint_shape, ToJolt(position), Quat::sIdentity(), EMotionType::Static, Layers::CHECKPOINT);

	JPH::BodyID id = bodyInterface.CreateAndAddBody(mesh_settings, EActivation::Activate);

	bodyInterface.SetIsSensor(id, true);

	nb_checkpoint++;

	return id.GetIndexAndSequenceNumber();
}



Physics::BodyHandle Physics::Loadmap(const glm::vec3& position)
{
	JPH::BodyInterface& bodyInterface = m_impl->physicsSystem.GetBodyInterface();

	std::ifstream file("./assets/game_area.joltobj", std::ios::binary);

	StreamInWrapper instream(file);

	ShapeSettings::ShapeResult mesh_shape_result = JPH::Shape::sRestoreFromBinaryState(instream);

	ShapeRefC mesh_shape = mesh_shape_result.Get();

	BodyCreationSettings mesh_settings(mesh_shape, ToJolt(position), Quat::sIdentity(), EMotionType::Static, Layers::NON_MOVING);

	/*Body* mesh = bodyInterface.CreateBody(mesh_settings);

	bodyInterface.AddBody(mesh->GetID(), EActivation::Activate);

	JPH::BodyID id = mesh->GetID();*/

	JPH::BodyID id = bodyInterface.CreateAndAddBody(mesh_settings, EActivation::Activate);

	return id.GetIndexAndSequenceNumber();
}

void Physics::OptimizeBroadPhase()
{
	m_impl->physicsSystem.OptimizeBroadPhase();
}


void Physics::UpdateVehiculeInput(bool ispaused)
{
	if(m_impl->vehicle_controller == nullptr)
		return;

	auto& inputHandler = InputHandler::get();

	JPH::BodyInterface& bodyInterface = m_impl->physicsSystem.GetBodyInterface();

	BodyID car_id = m_impl->car_body_id;

	float forward = 0.0f;
	float right = 0.0f;
	float brake = 0.0f;
	float hand_brake = 0.0f;

	if(inputHandler.GetKey(GLFW_KEY_UP).IsPressed())
		forward = 1.0f;
	else if(inputHandler.GetKey(GLFW_KEY_DOWN).IsPressed())
		forward = -1.0f;

	if(inputHandler.GetKey(GLFW_KEY_LEFT).IsPressed())
		right = -1.0f;
	else if(inputHandler.GetKey(GLFW_KEY_RIGHT).IsPressed())
		right = 1.0f;

	if(inputHandler.GetKey(GLFW_KEY_SPACE).IsPressed())
	{
		hand_brake = 1.0f;
		forward = 0.0f; // le frein à main annule l'accélérateur
	}

	if(forward != 0.0f)
	{
		if(m_impl->previous_forward * forward < 0.0f)
		{
			// vitesse le long de l'axe avant (Z local) de la voiture
			float velocity = (bodyInterface.GetRotation(car_id).Conjugated() * bodyInterface.GetLinearVelocity(car_id)).GetZ();
			if((forward > 0.0f && velocity < -0.1f) || (forward < 0.0f && velocity > 0.1f))
			{
				forward = 0.0f;
				brake = 1.0f;
			}
			else
				m_impl->previous_forward = forward; // arrêtée : on accepte le nouveau sens
		}
		else
			m_impl->previous_forward = forward;
	}

	m_impl->vehicle_controller->SetDriverInput(forward, right, brake, hand_brake);

	if(inputHandler.GetKey(GLFW_KEY_P).IsPressed() && !ispaused)
	{
		bodyInterface.SetPosition(car_id, ToJolt(last_position_save), JPH::EActivation::Activate);
		bodyInterface.SetRotation(car_id, ToJolt(last_rotation_save), JPH::EActivation::Activate);
		bodyInterface.SetLinearVelocity(car_id, ToJolt(last_linear_speed_save));
		bodyInterface.SetAngularVelocity(car_id, ToJolt(last_angular_speed_save));
	}
	else if(inputHandler.GetKey(GLFW_KEY_O).IsPressed() && !ispaused)
	{
		bodyInterface.SetPosition(car_id, ToJolt(last_position_save), JPH::EActivation::Activate);
		bodyInterface.SetRotation(car_id, ToJolt(last_rotation_save), JPH::EActivation::Activate);
		bodyInterface.SetLinearVelocity(car_id, {0.0f, 0.0f, 0.0f});
		bodyInterface.SetAngularVelocity(car_id, {0.0f, 0.0f, 0.0f});
	}
}


void Physics::Update(float dt)
{
	// Évite l'explosion de la simulation après une grosse pause (breakpoint, déplacement de fenêtre...)
	dt = std::min(dt, 0.1f);

	// Jolt recommande 1 étape de collision par 1/60 s (arrondi vers le haut)
	const int collisionSteps = std::max(1, static_cast<int>(std::ceil(dt * 60.0f)));

	m_impl->physicsSystem.Update(dt, collisionSteps, &m_impl->tempAllocator, &m_impl->jobSystem);

	// Réaction aux collisions :

	for(std::pair<BodyID, BodyID> p : m_impl->contactListener.Passage_Checkpoint)
	{
		JPH::BodyInterface& bodyInterface = m_impl->physicsSystem.GetBodyInterface();

		if(!bodyInterface.IsAdded(p.second))
			continue;

		std::cout << "Collision avec un checkpoint" << std::endl;

		nb_checkpoint_atteint++;

		std::cout << "Vous etes a " << nb_checkpoint_atteint << " sur " << nb_checkpoint << std::endl;
		
		if(GetNbCheckpoint_restant() == 0)
		{

			std::cout << "Bravo, vous avez franchis tous les checkpoints, vous avez gagne la partie !" << std::endl;
		}

		bodyInterface.RemoveBody(p.second);

		
		last_position_save = ToVulkan(bodyInterface.GetPosition(p.first));
		last_rotation_save = ToVulkan(bodyInterface.GetRotation(p.first));
		last_linear_speed_save = ToVulkan(bodyInterface.GetLinearVelocity(p.first));
		last_angular_speed_save = ToVulkan(bodyInterface.GetAngularVelocity(p.first));
	}

	m_impl->contactListener.Passage_Checkpoint.clear();
}

void Physics::AddGravity(glm::vec3 g)
{
	m_impl->physicsSystem.SetGravity(ToJolt(g));
}

bool Physics::IsBodyActive(BodyHandle handle) const
{
	return m_impl->physicsSystem.GetBodyInterface().IsAdded(JPH::BodyID(handle));
}



glm::vec3 Physics::GetPosition(BodyHandle handle) const
{
	JPH::RVec3 p = m_impl->physicsSystem.GetBodyInterface().GetPosition(JPH::BodyID(handle));
	return glm::vec3(p.GetX(), p.GetY(), p.GetZ());
}

glm::quat Physics::GetRotation(BodyHandle handle) const
{
	JPH::Quat q = m_impl->physicsSystem.GetBodyInterface().GetRotation(JPH::BodyID(handle));
	return glm::quat(q.GetW(), q.GetX(), q.GetY(), q.GetZ()); // glm : w en premier
}

short Physics::GetNbCheckpoint() const
{
	return nb_checkpoint;
}

short Physics::GetNbCheckpoint_atteint() const
{
	return nb_checkpoint_atteint;
}

short Physics::GetNbCheckpoint_restant() const
{
	return nb_checkpoint - nb_checkpoint_atteint;
}


// Fonction permettant surtout le Debug en affichant les positions de chacun des triangles de notre objet
vector<Vertex> Physics::GetTriangles(BodyHandle handle) const
{
	JPH::BodyInterface& bodyInterface = m_impl->physicsSystem.GetBodyInterface();

	if(!bodyInterface.IsAdded(JPH::BodyID(handle)))
	{
		return {};
	}

	vector<Vertex> v{};

	JPH::RefConst<JPH::Shape> shape = bodyInterface.GetShape(JPH::BodyID(handle));
	JPH::RVec3 positionCOM = bodyInterface.GetCenterOfMassPosition(JPH::BodyID(handle));
	JPH::Quat rotation = bodyInterface.GetRotation(JPH::BodyID(handle));

	JPH::Shape::GetTrianglesContext context;
	shape->GetTrianglesStart(
		context,
		JPH::AABox::sBiggest(),
		JPH::Vec3(positionCOM),
		rotation,
		JPH::Vec3::sReplicate(1.0f));

	constexpr int cMaxTriangles = 10000;
	JPH::Float3 vertices[cMaxTriangles * 3];

	while(true)
	{
		int triangleCount = shape->GetTrianglesNext(context, cMaxTriangles, vertices);
		if(triangleCount == 0)
		{
			break;
		}

		for(int i = 0; i < triangleCount; ++i)
		{
			v.push_back(Vertex(ToVulkan(JPH::Vec3(vertices[i]))));
		}
	}
	return v;
}

void Physics::setPosition(BodyHandle handle, const glm::vec3& position)
{
	JPH::BodyInterface& bodyInterface = m_impl->physicsSystem.GetBodyInterface();

	if (bodyInterface.GetObjectLayer(JPH::BodyID(handle)) == Layers::VEHICULE)
	{
		last_position_save = position;
		last_rotation_save = glm::identity<glm::quat>();
		last_linear_speed_save = {0.0, 0.0 ,0.0};
		last_angular_speed_save = {0.0, 0.0, 0.0};
	}

	bodyInterface.SetPositionAndRotation(JPH::BodyID(handle), ToJolt(position), JPH::Quat::sIdentity(), EActivation::Activate);
	bodyInterface.SetLinearAndAngularVelocity(JPH::BodyID(handle), JPH::Vec3{}, JPH::Vec3{});
}

void Physics::ResetCheckpoints()
{
	JPH::BodyInterface& bodyInterface = m_impl->physicsSystem.GetBodyInterface();

	JPH::BodyIDVector body_ids;

	m_impl->physicsSystem.GetBodies(body_ids);

	for (const JPH::BodyID& id : body_ids)
	{
		if (bodyInterface.GetObjectLayer(id) == Layers::CHECKPOINT)
		{
			bodyInterface.RemoveBody(id);
		}
	}

	nb_checkpoint = 0;

	nb_checkpoint_atteint = 0;
}
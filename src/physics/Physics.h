#pragma once

#include <Jolt/Jolt.h>

#include <cstdint>
#include <memory>

#include <glm/vec3.hpp>
#include <glm/gtc/quaternion.hpp>
#include <graphics/vertex.hpp>

#include <Jolt/Physics/Collision/Shape/Shape.h>

// API Jolt Physics.
class Physics
{
public:
	// BodyID de Jolt, comme ça pas besoin d'inclure du Jolt en externe
	using BodyHandle = std::uint32_t;

	Physics();
	~Physics();

	// Non copiable
	Physics(const Physics&) = delete;
	Physics& operator=(const Physics&) = delete;

	// Crée un corps immobile (sol, mur...). halfExtents = demi-dimensions de la boîte.
	BodyHandle AddStaticBox(const glm::vec3& halfExtents, const glm::vec3& position);

	// Crée un corps qui subit les forces.
	BodyHandle AddDynamicBox(const glm::vec3& halfExtents, const glm::vec3& position);

	// Crée un corps "fantôme" (=immobile) sans collision
	BodyHandle AddGhostBox(const glm::vec3& halfExtents, const glm::vec3& position);

	// Crée le véhicule
	BodyHandle AddKart(const glm::vec3& position);

	// Pour l'instant sous forme de boîte
	BodyHandle AddCheckpoint(const float inHalfHeight, float inRadius, const glm::vec3& position);

	//Load le mesh des checkpoints
	BodyHandle LoadCheckpoint(const glm::vec3& position);

	// Se sert du fichier (déjà enregistré = ./assets/game_area.joltobj) pour charger le terrain
	BodyHandle Loadmap(const glm::vec3& position);

	// À appeler une fois après avoir ajouté un lot de corps pour optimiser
	void OptimizeBroadPhase();

	// Rentre les inputs du véhicule
	void UpdateVehiculeInput(bool ispaused);

	// Avance la simulation de dt secondes
	void Update(float dt);

	// Ajoute/Modifie la gravité
	void AddGravity(glm::vec3);

	// Vérifie qu'un objet est toujours actif (fait avec IsAdded)
	bool IsBodyActive(BodyHandle handle) const;

	// Lecture de l'état d'un corps, pour positionner le modèle à dessiner.
	glm::vec3 GetPosition(BodyHandle handle) const;
	glm::quat GetRotation(BodyHandle handle) const;

	short GetNbCheckpoint() const;

	short GetNbCheckpoint_atteint() const;

	short GetNbCheckpoint_restant() const;

	std::vector<Vertex> GetTriangles(BodyHandle handle) const; 

	void setPosition(BodyHandle handle, const glm::vec3& position);

	void ResetCheckpoints();

private:
	struct Impl;
	std::unique_ptr<Impl> m_impl;

	short nb_checkpoint;
	short nb_checkpoint_atteint;

	glm::vec3 last_position_save{};
	glm::quat last_rotation_save;
	glm::vec3 last_linear_speed_save{};
	glm::vec3 last_angular_speed_save{};

	bool checkpoint_already_loaded = false;
	JPH::ShapeRefC checkpoint_shape;
};
#define _USE_MATH_DEFINES // To get M_PI
#include <math.h>

#include "pendulum.h"
#ifdef PENDULUM_RENDER
#include "render.h"
#endif

const double Pendulum::MAX_SPEED = 8.0;
const double Pendulum::MAX_TORQUE = 2.0;
const double Pendulum::TIME_DELTA = 0.05;
const double Pendulum::G = 9.81;
const double Pendulum::MASS = 1.0;
const double Pendulum::LENGTH = 1.0;
const double Pendulum::STABILITY_THRESHOLD = 0.1;


void Pendulum::setAngle(double newValue)
{
	this->dataSources.at(0).setScalarAt<double>(newValue, 0);
}

void Pendulum::setVelocity(double newValue)
{
	this->dataSources.at(0).setScalarAt<double>(newValue, 1);
}

double Pendulum::getAngle() const
{
	return this->dataSources.at(0).view().getScalarAt<double>(0);
}

double Pendulum::getVelocity() const
{
	return this->dataSources.at(0).view().getScalarAt<double>(1);
}

void Pendulum::reset(size_t seed)
{
	// Reset the RNG
	this->rng.setSeed(seed);

	// Set initial state
	this->setAngle(this->rng.getDouble(-M_PI, M_PI));
	this->setVelocity(this->rng.getDouble(-1.0, 1.0));
	this->nbActionsExecuted = 0;
	this->totalReward = 0.0;
	this->lastTorque = 0.0;
}

double Pendulum::getActionFromID(const uint64_t& actionID)
{
	double result = (actionID == 0) ? 0.0 : this->availableActions.at((actionID - 1) % availableActions.size());
	return (actionID <= availableActions.size()) ? result : -result;
}

void Pendulum::applyAction(const Data::DataValue& action)
{
	// Get the action
	double currentAction;
	if (this->discretizedActions) {
		uint64_t actionID = action.getScalar<size_t>();
		currentAction = getActionFromID(actionID);
	}
	else {
		// The action is the torque.
		currentAction = action.view().getScalarAt<double>(0);
	}
	this->lastTorque = currentAction;
	currentAction *= Pendulum::MAX_TORQUE;

	// Get current state
	double angle = this->getAngle();
	double velocity = this->getVelocity();

	// Compute current reward
	double angleToUpward = fmod((angle + M_PI), (2.f * M_PI)) - M_PI;
	double reward = -((angleToUpward * angleToUpward) + 0.2f * (velocity * velocity) + 0.01f * (currentAction * currentAction));

	// Store and accumulate reward
	this->rewardHistory[this->nbActionsExecuted % REWARD_HISTORY_SIZE] = reward;
	this->nbActionsExecuted++;
	this->totalReward += reward;

	// Update angular velocity
	velocity = velocity + ((-3.0) * G / (2.0 * LENGTH) * (sin(angle + M_PI)) +
		(3.f / (MASS * LENGTH * LENGTH)) * currentAction) * TIME_DELTA;
	velocity = std::fmin(std::fmax(velocity, -MAX_SPEED), MAX_SPEED);

	// Update angle
	angle = angle + velocity * TIME_DELTA;

	// Save new pendulum state
	this->setAngle(angle);
	this->setVelocity(velocity);
}

bool Pendulum::isCopyable() const
{
	return true;
}

std::shared_ptr<Evaluation::ReinforcementEnvironment> Pendulum::cloneSharedPtr() const
{
	// The data sources cannot be copied, a new Pendulum is built (it is reset before each evaluation).
	return std::make_shared<Pendulum>(this->discretizedActions, this->availableActions);
}

double Pendulum::getLastReward() const
{
	if (isTerminal()) {
		// 10/ln(nbActions-MinimumNumberOfActionToConsiderStability)
		// The +2 is added to avoid dividing by ln(1) = 0.
		return 10.0 / std::log(((double)this->nbActionsExecuted - (double)Pendulum::REWARD_HISTORY_SIZE + 2.0));
	}
	else if (this->nbActionsExecuted == this->maxSteps) {
		return this->totalReward / (double)this->nbActionsExecuted;
	} else {
		return 0.0;
	}
}

bool Pendulum::isTerminal() const
{
	bool result = false;

	// Is the history long enough to check stability
	if (this->nbActionsExecuted >= Pendulum::REWARD_HISTORY_SIZE) {
		// Compute mean reward
		double accumulatedReward = 0.0;
		for (auto idx = 0; idx < Pendulum::REWARD_HISTORY_SIZE; idx++) {
			accumulatedReward += this->rewardHistory[idx];
		}
		accumulatedReward /= (double)Pendulum::REWARD_HISTORY_SIZE;

		// Check stability
		result = (fabs(accumulatedReward) < Pendulum::STABILITY_THRESHOLD);
	}

	// The history is too short, or the pendulum was not stabilized.
	return result;
}

void Pendulum::render()
{
#ifdef PENDULUM_RENDER
	Render::addFrame(this->nbActionsExecuted, this->getAngle(), this->lastTorque);
#else
	throw std::runtime_error("Pendulum::render: the pendulum is built without render, set PENDULUM_RENDER to ON");
#endif
}

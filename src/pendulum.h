#ifndef PENDULUM_H
#define PENDULUM_H

#include <gegelati.h>

/**
* \brief Inverted pendulum LearningEnvironment.
*
* The code of the class is adapted from Florian Arrestier's code released
* under CECILL-C License.
* Link: https://github.com/preesm/preesm-apps/tree/master/org.ietr.preesm.reinforcement_learning
*/
class Pendulum : public Evaluation::ReinforcementEnvironment
{
private:
	/// Maximum angular velocity of the pendulum.
	static constexpr double MAX_SPEED = 8.0;
	/// Maximum torque applied to the pendulum.
	static constexpr double MAX_TORQUE = 2.0;
	/// Duration of a step.
	static constexpr double TIME_DELTA = 0.05;
	/// Gravity.
	static constexpr double G = 9.81;
	/// Mass of the pendulum.
	static constexpr double MASS = 1.0;
	/// Length of the pendulum.
	static constexpr double LENGTH = 1.0;
	/// Number of rewards kept to check the stability.
	static constexpr size_t REWARD_HISTORY_SIZE = 300;
	/// Mean reward under which the pendulum is stable.
	static constexpr double STABILITY_THRESHOLD = 0.1;

	/**
	* \brief Available actions for the LearningAgent.
	*
	* Each number $a$ in this list, with $a \in ]0.0;1.0], corresponds to two
	* actions available for the LearningAgent: $a*MAX_TORQUE$ and
	* $-a*MAX_TORQUE$.
	* An additional action 0.0 is always available to the LearningAgent.
	*
	* A total of availableAction.size()*2 + 1 actions are thus available to
	* the LearningAgent, through the doAction() method.
	*
	* Only used when the actions are discretized.
	*/
	const std::vector<double> availableActions;

	/**
	* \brief Are the actions discretized.
	*
	* If true, an action is the ID of a torque (see availableActions comment).
	* Otherwise, an action is one value: the torque, as a fraction of
	* MAX_TORQUE in [-1.0; 1.0].
	*/
	const bool discretizedActions;

	/// Randomness control
	RNG::RNG rng;

	/// Reward history for score computation
	double rewardHistory[REWARD_HISTORY_SIZE] = { 0.0 };

	/// Total reward accumulated since the last reset
	double totalReward = 0.0;

	/// Number of actions since the last reset
	uint64_t nbActionsExecuted = 0;

	/// Torque of the last action, as a fraction of MAX_TORQUE in [-1.0; 1.0] (shown by render).
	double lastTorque = 0.0;

	// The current angle and velocity provided to the individuals are stored in
	// dataSources.at(0) (see ReinforcementEnvironment).
	// Current angle of the pendulum in [-M_PI; M_PI]
	// Current velocity of the pendulum in [-1;1]

protected:
	/// Setter for angle state
	void setAngle(double newValue);

	/// Setter for velocity
	void setVelocity(double newValue);

	/// Inherited via ReinforcementEnvironment
	virtual void applyAction(const Data::DataValue& action) override;

public:
	/// Maximum number of actions per episode.
	static constexpr uint64_t MAX_STEPS = 1000;

	/**
	* \brief Default constructor.
	* 
	* To handle both a continuous and a discretized mode, the Pendulum cannot use the DiscreteRL and continuousRL environments class.
	*
	* Attributes angle and velocity are set to 0.0 by default.
	*
	* \param[in] discretizedActions whether the actions are discretized (see discretizedActions comment).
	* \param[in] actions the available actions when they are discretized (see
	* availableActions comment).
	*/
	Pendulum(bool discretizedActions = false, std::vector<double> actions = {}) :
		ReinforcementEnvironment(
			{ Dimensions::Requirement(Data::DataType::type<double>({ 2 })) },
			discretizedActions
				? Dimensions::Requirement(Data::DataType::type<size_t>(),
					Constraints::NumericRange<size_t>::between(0, actions.size() * 2)) // see availableActions comment.
				: Dimensions::Requirement(Data::DataType::type<double>({ 1 }),
					Constraints::NumericRange<double>::between(-1.0, 1.0)),
			MAX_STEPS),
		availableActions{ actions },
		discretizedActions{ discretizedActions }
	{
		this->dataSources.push_back(Data::DataValue::array1d(std::vector<double>{ 0.0, 0.0 }));
	};

	/// Getter for angle state
	double getAngle() const;

	/// Getter for velocity
	double getVelocity() const;

	/// Inherited via ReinforcementEnvironment
	virtual void reset(size_t seed = 0) override;

	/**
	* \brief Get the action from its associated ID.
	*
	* \param[in] actionID the integer representing the selected action.
	* \return the torque applied to the pendulum.
	*/
	double getActionFromID(const uint64_t& actionID);

	/// Inherited via ReinforcementEnvironment
	virtual bool isCopyable() const override;

	/// Inherited via ReinforcementEnvironment
	virtual std::shared_ptr<Evaluation::ReinforcementEnvironment> cloneSharedPtr() const override;

	/**
	* \brief Get the reward of the last action.
	*
	* The reward is always negative, and closer to 0 when the pendulum is
	* upward and still. The rewards are summed during an evaluation.
	*
	* \return the reward of the last action, 0.0 if no action was done since
	* the last reset.
	*/
	virtual double getLastReward() const override;

	/**
	* \brief Is the pendulum considered stabilized.
	*
	* If the mean reward over the recent rewardHistory is lower than a fixed
	* threshold, then the pendulum is considered to be stable in the upward
	* position and the learningAgent has succeded in stabilizing it.
	*
	* \return true if the pendulum has been stabilized, false otherwise.
	*/
	virtual bool isTerminal() const override;

	/**
	* \brief Show the pendulum in a window (see Render::addFrame).
	*
	* Each episode rendered is a replay of the window, shown while the
	* training goes on.
	*
	* \throw std::runtime_error if the pendulum is built without render
	* (PENDULUM_RENDER is OFF).
	*/
	virtual void render() override;
};

#endif // PENDULUM_H

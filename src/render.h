#ifndef RENDER_H
#define RENDER_H
/*
* The code of the renderer is adapted from Florian Arrestier's code released
* under CECILL - C License.
* Link : https://github.com/preesm/preesm-apps/tree/master/org.ietr.preesm.reinforcement_learning
*/

#include <cstdint>

#define DISPLAY_W 500
#define DISPLAY_H 500

#define PATH_PENDULUM PROJECT_ROOT_PATH "/dat/pendulum.png"
#define PATH_ARROW PROJECT_ROOT_PATH "/dat/arrow.png"
#define PATH_TTF PROJECT_ROOT_PATH "/dat/DejaVuSans.ttf"
/**
* Namespace for rendering pendulum with the SDL2 lib.
*/
namespace Render {
	/**
	* \brief Add a frame to the replay shown by the display.
	*
	* The first frame starts the display in its own thread (see
	* controllerLoop), so the replays are shown while the training goes on.
	* A frame 0 starts a new replay, which replaces the previous one.
	* When the program ends, it waits for the window to be closed.
	*
	* \param[in] frame number of the frame in its replay.
	* \param[in] angle angle of the pendulum.
	* \param[in] torque torque applied to the pendulum, as a fraction of the
	* maximum torque in [-1.0; 1.0].
	*/
	void addFrame(uint64_t frame, double angle, double torque);

	/**
	* \brief Controller loop for the display of replays.
	*
	* Function initialazing and controlling a display rendering replays of the
	* pendulum oscillations, added by addFrame.
	* This function is launched in its own thread by addFrame.
	*
	* Keys: 't' deactivates and reactivates the new replays, 'q' (or closing
	* the window) closes the display.
	*/
	void controllerLoop();

	/**
	 * \brief Initializes SDL renderer and TTF font
	 *
	 * \return false if the display could not be initialized.
	 */
	bool renderInit();

	/**
	* \brief Function for rendering text in the displayed window.
	*
	* \param[in] text The string of character to display.
	* \param[in] posX Abscissa of the text top-left corner.
	* \param[in] posY Ordinate of the text top-left corner.
	*/
	void displayText(const char* text, int posX, int posY);

	/**
	 * \brief Display the environment.
	 *
	 * \param[in] state Current angle of the pendulum to display.
	 * \param[in] torque Current torque applied to the pendulum.
	 * \param[in] frame Number of the frame in its replay.
	 * \param[in] replay Number of the replay.
	 * \return An integer value is returned to the controller loop depending
	 * on the action made by the user:
	 * - -1: Close the display.
	 * -  0: No event
	 * -  1: Toggle display of the new replays.
	 */
	int renderEnv(float* state, float* torque, uint64_t frame, uint64_t replay);

	/**
	 * \brief Close SDL and destroy opened textures.
	 */
	void renderFinalize();
}

#endif // RENDER_H

// https://gist.github.com/josephowen/364835b2144b28b694356a81764a4c99

// Adapted from GetTilter.ino by mtylpg (https://gist.github.com/mtylpg/46894f8d53a04e0ebefab4766588d948)
// Originally from Circuit Playground Accelerometer Mouse Example (accel_mouse.ino) by Tony DiCola

#include <Adafruit_CircuitPlayground.h>
#include <Mouse.h>
#include <Wire.h>
#include <SPI.h>
#include <Keyboard.h> //needed for console inputs


//tracking info for the console

// info for each console button
#define DEBOUNCE_TIME 50  //measured in millis
#define NUM_CONSOLE_INPUTS 3
struct ButtonInfo{
  int key;   //the keyboard key that will be presed / released
  int pin;    //the input pin to connect to

  int prev_live_state;      //state last time we checked
  int prev_stable_state;    //state last time we declared it stable

  //when this is more than DEBOUNCE_TIME millis ago, we declare the state stable
  unsigned long last_unstable_time; 
};
ButtonInfo console_inputs[NUM_CONSOLE_INPUTS];

//timing out
unsigned long last_input_time;
unsigned long idle_time_for_reset_key = 10L * 60L * 1000L;    //measured in millis

float last_x_mouse = 0;
float last_y_mouse = 0;
float combined_mouse_delta_to_count_as_movement = 0.6f;

//NOW BACK TO JOSEPH'S CODE

// Automatically detects whether this is a Circuit Playground Classic or a
// Circuit Playground Express. Chooses which way to map the board axis to the
// mouse axis based on accelerometer orientation, and sets pin IDs appropriately.
#ifdef __AVR__  // Circuit Playground Classic
  #define ACCEL_X_RIGHT_Y_FORWARD false
  #define LEFT_MOUSE_PIN 10
  #define RIGHT_MOUSE_PIN 1
#else
  #define ACCEL_X_RIGHT_Y_FORWARD true
  #define LEFT_MOUSE_PIN A3
  #define RIGHT_MOUSE_PIN A7
#endif

// Configuration values to adjust the sensitivity and speed of the mouse.
// Mouse will not move in that dimension if the accelerometer reading is below ACCEL_MIN,
// and will move at the maximum speed if the accelerometer reading is at or above ACCEL_MAX.
// Otherwise, it will move at a linearly interpolated speed between 0 and MOUSE_MAX_SPEED
// based on the accelerometer's reading between ACCEL_MIN and ACCEL_MAX.

// X axis (left/right) configuration:
#define XACCEL_MIN 0.1      // Minimum range of X axis acceleration, values below
                            // this won't move the mouse at all.
#define XACCEL_MAX 9.0      // Maximum range of X axis acceleration, values above
                            // this will move the mouse as fast as possible.
#define XMOUSE_MAX_SPEED 1600   // Maximum mouse X axis movement in pixels per second.

// Y axis (up/down) configuration:
// Note that the meaning of these values is exactly the same as the X axis above,
// just applied to the Y axis and up/down mouse movement.  You probably want to
// keep these values the same as for the X axis (which is the default, they just
// read the X axis values but you can override with custom values).
#define YACCEL_MIN XACCEL_MIN
#define YACCEL_MAX XACCEL_MAX
#define YMOUSE_MAX_SPEED XMOUSE_MAX_SPEED // Maximum mouse Y axis movement in pixels per second.

// Track time since last update, in milliseconds, in order to calculate delta time.
unsigned long last_millis;
// Track part of mouse movement that was lost when converting from float to int.
float leftover_x_mouse;
float leftover_y_mouse;
// Track whether each mouse button is currently pressed.
bool left_mouse_button_already_down;
bool right_mouse_button_already_down;

// Floating point linear interpolation function that takes a value inside one
// range and maps it to a new value inside another range.  This is used to transform
// each axis of acceleration to mouse velocity/speed. See this page for details
// on the equation: https://en.wikipedia.org/wiki/Linear_interpolation
float lerp(float x, float x0, float x1, float y0, float y1) {
  // Check if the input value (x) is outside its desired range and clamp to
  // those min/max y values.
  if (x <= x0) {
    return y0;
  } else if (x >= x1) {
    return y1;
  }
  // Otherwise compute the value y based on x's position within its range and
  // the desired y min & max.
  return y0 + (y1-y0)*((x-x0)/(x1-x0));
}


void setup() {
  // Initialize Circuit Playground library.
  CircuitPlayground.begin();
  // Initialize Arduino mouse library.
  Mouse.begin();
  pinMode(LEFT_MOUSE_PIN, INPUT_PULLUP);
  pinMode(RIGHT_MOUSE_PIN, INPUT_PULLUP);

  last_millis = millis();
  leftover_x_mouse = 0;
  leftover_y_mouse = 0;
  left_mouse_button_already_down = false;
  right_mouse_button_already_down = false;

  //Andy's console setup

  //mark the pins for the console buttons
  console_inputs[0].pin = 0;
  console_inputs[1].pin = 2;
  console_inputs[2].pin = 3;
  //mark the keystrokes for the console buttons
  console_inputs[0].key = 'k';
  console_inputs[1].key = KEY_LEFT_ARROW;
  console_inputs[2].key = KEY_RIGHT_ARROW;
  //general setup
  for(int i=0; i<NUM_CONSOLE_INPUTS; i++){
    console_inputs[i].prev_live_state = LOW;
    console_inputs[i].prev_live_state = console_inputs[i].prev_live_state;
    console_inputs[i].last_unstable_time = millis();
    pinMode(console_inputs[i].pin, INPUT_PULLUP);
  }

  //Serial.begin(9600);     //remove when not testing
}


void loop() {
  //check the console buttons
  for(int i=0; i<NUM_CONSOLE_INPUTS; i++){
    //read the pin
    int cur_state = digitalRead( console_inputs[i]. pin );

    //if this is different from last check, we're unstable
    if (cur_state != console_inputs[i].prev_live_state){
      //reset the timer
      console_inputs[i].last_unstable_time = millis();
    }

    //if we've been stable for a while, check if the value has changed
    if( millis()-console_inputs[i].last_unstable_time > DEBOUNCE_TIME ){

      //check if this is a falling edge
      if (cur_state == LOW && console_inputs[i].prev_stable_state == HIGH){
        Keyboard.press(console_inputs[i].key);
        last_input_time = millis();
      }
      //or a rising edge
      if (cur_state == HIGH && console_inputs[i].prev_stable_state == LOW){
        Keyboard.release(console_inputs[i].key);
        last_input_time = millis();
      }

      //then store it
      console_inputs[i].prev_stable_state = cur_state;
    }

    //always store our live state
    console_inputs[i].prev_live_state = cur_state;
  }

  //check how long we've been running with no input and reset the launcher if we need to
  if (millis() - last_input_time > idle_time_for_reset_key){
    last_input_time = millis();
    Keyboard.press('k');
    delay(10);
    Keyboard.release('k');
  }

  // JOSEPH'S CODE CONTINUES BLELOW

  // Check if the slide switch is enabled (on +) and if not then just exit out
  // and run the loop again.  This lets you turn on/off the mouse movement with
  // the slide switch.
  CircuitPlayground.clearPixels();
  if (!CircuitPlayground.slideSwitch()) {
    for(int i=0; i<10; i++){
      CircuitPlayground.setPixelColor(i, 20+random(10), 0, 0);
    }
    return;
  }

  // Grab x, y acceleration values (in m/s^2).
  float x;
  float y;
  if (ACCEL_X_RIGHT_Y_FORWARD) {
    // Circut Playground Express accelerometer is mounted with positive X right and positive Y forward
    x = -CircuitPlayground.motionX();
    y = CircuitPlayground.motionY();
  } else {
    // Circut Playground Classic accelerometer is mounted with positive X forward and positive Y left
    x = CircuitPlayground.motionY();
    y = CircuitPlayground.motionX();
  }
  // Interpolate accelerometer x and y absolute values from 0 to 1.
  // Absolute value and then add sign back later in order to more easily apply deadzone.
  float x_tilt_mag = abs(x);
  float x_tilt = lerp(x_tilt_mag, XACCEL_MIN, XACCEL_MAX, 0.0, 1.0);
  float x_brightness = x_tilt;
  float y_tilt_mag = abs(y);
  float y_tilt = lerp(y_tilt_mag, YACCEL_MIN, YACCEL_MAX, 0.0, 1.0);
  float y_brightness = y_tilt;
  // Change the mouse direction based on the direction of the acceleration.
  if (x < 0) {
    x_tilt *= -1.0;
  }
  if (y < 0) {
    y_tilt *= -1.0;
  }

  unsigned int new_millis = millis();
  // Calculate number of seconds elapsed since last mouse move.
  float delta_time = (new_millis - last_millis) / 1000.0;
  last_millis = new_millis;
  // Multiply tilt value by mouse speed and delta_time, and add previous leftover values.
  float actual_x_mouse = x_tilt * XMOUSE_MAX_SPEED * delta_time + leftover_x_mouse;
  float actual_y_mouse = y_tilt * YMOUSE_MAX_SPEED * delta_time + leftover_y_mouse;
  // Floor mouse movement values to an integer because mouse can only be moved by integer values.
  float x_mouse = floor(actual_x_mouse);
  float y_mouse = floor(actual_y_mouse);
  // Track what was truncated when flooring, to be added next interation. This keeps the mouse
  // speed more consistent and less processing-rate dependent. Mouse movement per loop is typically
  // less than 30, so the fractional part is not insignificant.
  // For example, if we are attempting to move the mouse at 14.25 pixels per loop, this will mean
  // we move the mouse 14 pixels on 3 loop iterations and then 15 on the 4th iteration.
  leftover_x_mouse = actual_x_mouse - x_mouse;
  leftover_y_mouse = actual_y_mouse - y_mouse;

  // Move mouse. Note that x_mouse and y_mouse must both be with [-127, 127].
  // With the loop speed and max mouse speed as they are, this is essentially guaranteed.
  Mouse.move((int)x_mouse, (int)y_mouse, 0);

  // Set the LED brightness values based on the orientation of the Circuit Playground.
  if (x_mouse < 0 ) {
    CircuitPlayground.setPixelColor(1, 50 * x_brightness, 50 * x_brightness, 255 * x_brightness);
    CircuitPlayground.setPixelColor(2, 50 * x_brightness, 50 * x_brightness, 255 * x_brightness);
    CircuitPlayground.setPixelColor(3, 50 * x_brightness, 50 * x_brightness, 255 * x_brightness);
  } else {
    CircuitPlayground.setPixelColor(6, 50 * x_brightness, 50 * x_brightness, 255 * x_brightness);
    CircuitPlayground.setPixelColor(7, 50 * x_brightness, 50 * x_brightness, 255 * x_brightness);
    CircuitPlayground.setPixelColor(8, 50 * x_brightness, 50 * x_brightness, 255 * x_brightness);
  }
  if (y_mouse < 0 ) {
    CircuitPlayground.setPixelColor(0, 50 * y_brightness, 50 * y_brightness, 255 * y_brightness);
    CircuitPlayground.setPixelColor(9, 50 * y_brightness, 50 * y_brightness, 255 * y_brightness);
  } else {
    CircuitPlayground.setPixelColor(4, 50 * y_brightness, 50 * y_brightness, 255 * y_brightness);
    CircuitPlayground.setPixelColor(5, 50 * y_brightness, 50 * y_brightness, 255 * y_brightness);
  }

  //check for timeouts
  float mouse_x_delta = abs(last_x_mouse - x);
  float mouse_y_delta = abs(last_y_mouse - y);

  if(mouse_x_delta + mouse_y_delta >= combined_mouse_delta_to_count_as_movement){
    last_input_time = millis();
  }

  last_x_mouse = x;
  last_y_mouse = y;

  // Serial.print( "x "  );
  // Serial.println( mouse_x_delta );
  // Serial.print( "y "  );
  // Serial.println( mouse_y_delta );
  // Serial.print( "time since "  );
  // Serial.println( (millis()-last_input_time) );

  // Small delay to wait for button state changes and slow down processing a bit.
  delay(10);

  // Grab a second button state reading to check if the buttons were pressed or
  // released. Values are inverted as digitalRead() will return false when the
  // button is pressed and true otherwise.
  bool left_mouse_button_down = !digitalRead(LEFT_MOUSE_PIN);
  bool right_mouse_button_down = !digitalRead(RIGHT_MOUSE_PIN);

  // Check for left button pressed / released.
  if (left_mouse_button_down && !left_mouse_button_already_down) {
    // Was not down but is now, button was pressed!
    Mouse.press(MOUSE_LEFT);
    last_input_time = millis();
  } else if (!left_mouse_button_down && left_mouse_button_already_down) {
    // Was down but is not anymore, button was released!
    Mouse.release(MOUSE_LEFT);
    last_input_time = millis();
  }
  // Check for right button pressed / released.
  if (right_mouse_button_down && !right_mouse_button_already_down) {
    // Was not down but is now, button was pressed!
    Mouse.press(MOUSE_RIGHT);
    last_input_time = millis();
  } else if (!right_mouse_button_down && right_mouse_button_already_down) {
    // Was down but is not anymore, button was released!
    Mouse.release(MOUSE_RIGHT);
    last_input_time = millis();
  }
  left_mouse_button_already_down = left_mouse_button_down;
  right_mouse_button_already_down = right_mouse_button_down;
}
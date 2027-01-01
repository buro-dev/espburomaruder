#include "Switches.h"

Switches::Switches() {
	this->pin = 0;
	this->pressed = false;
	this->hold_lim = 2000;
	this->cur_hold = 0;
	this->isheld = false;
	this->is_analog = false;
	this->analog_threshold = 0;
	this->analog_high = false;
	
	pinMode(this->pin, INPUT);
	
	return;
}

Switches::Switches(int pin, uint32_t hold_lim, bool pullup) {
	this->pin = pin;
	this->pullup = pullup;
	this->pressed = false;
	this->hold_lim = hold_lim;
	this->cur_hold = 0;
	this->isheld = false;
	this->is_analog = false;
	this->analog_threshold = 0;
	this->analog_high = false;
	
  if (pullup)
  	pinMode(this->pin, INPUT_PULLUP);
  else
    pinMode(this->pin, INPUT_PULLDOWN);
	
	return;
}

Switches::Switches(int pin, uint32_t hold_lim, int analog_threshold, bool analog_high) {
	this->pin = pin;
	this->pullup = false;
	this->pressed = false;
	this->hold_lim = hold_lim;
	this->cur_hold = 0;
	this->isheld = false;
	this->is_analog = true;
	this->analog_threshold = analog_threshold;
	this->analog_high = analog_high;

	pinMode(this->pin, INPUT);

	return;
}

int Switches::getPin() {
	return this->pin;
}

bool Switches::getPullup() {
	return this->pullup;
}

bool Switches::isHeld() {
	if (this->pressed) {
		this->isheld = (millis() - this->hold_init) >= this->hold_lim;
	} else {
		this->isheld = false;
	}
	return this->isheld;
}

bool Switches::getButtonState() {
	if (this->is_analog) {
		int32_t sum = analogRead(this->pin) + analogRead(this->pin) + analogRead(this->pin);
		int val = (int)(sum / 3);
		const int hyst = 220;
		if (this->analog_high)
			return this->pressed ? (val > (this->analog_threshold - hyst)) : (val > this->analog_threshold);
		else
			return this->pressed ? (val < (this->analog_threshold + hyst)) : (val < this->analog_threshold);
	}

	int buttonState = digitalRead(this->pin);
	
	if ((this->pullup) && (buttonState == LOW))
		return true;
	else if ((!this->pullup) && (buttonState == HIGH))
		return true;
	else
		return false;
}

bool Switches::isPressedNow() {
	return this->getButtonState();
}

bool Switches::justPressed() {
	bool btn_state = this->getButtonState();
	
	// Button was JUST pressed
	if (btn_state && !this->pressed) {
		this->hold_init = millis();
		this->isheld = false;
		this->pressed = btn_state;
		return true;
	}
	else if (btn_state) { // Button is STILL pressed
		// Check if button is held
		//Serial.println("cur_hold: " + (String)this->cur_hold);
		if ((millis() - this->hold_init) < this->hold_lim) {
			this->isheld = false;
		}
		else {
			this->isheld = true;
		}
		
		this->pressed = btn_state;
		return false;
	}
	else { // Button is not pressed
		this->pressed = btn_state;
		this->isheld = false;
		return false;
	}
}

bool Switches::justReleased() {
	bool btn_state = this->getButtonState();
	
	if (btn_state && !this->pressed) {
		this->hold_init = millis();
		this->isheld = false;
		this->pressed = true;
		return false;
	}
	// Button was JUST released
	if (!btn_state && this->pressed) {
		this->isheld = false;
		this->pressed = false;
		return true;
	}
	this->pressed = btn_state;
	return false;
}

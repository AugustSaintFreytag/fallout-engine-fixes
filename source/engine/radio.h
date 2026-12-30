#pragma once

#include <vector>

namespace sef::engine {

	bool IsRadioOn();

	void* GetCurrentRadioStation();

	std::vector<void*> GetSortedNearbyRadioStations();

	void SetRadioOn(bool isOn);

	void SetRadioStation(void* station);

}

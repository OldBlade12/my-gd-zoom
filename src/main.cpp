#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <algorithm>

using namespace geode::prelude;

class $modify(ZoomPauseLayer, PauseLayer) {
    void customSetup() {
        PauseLayer::customSetup();
        this->setMouseEnabled(true);
    }

    bool scrollWheel(float y, float x) {
        if (auto playLayer = PlayLayer::get()) {
            float currentScale = playLayer->getScale();
            float step = (y < 0) ? 0.15f : -0.15f;
            float newScale = std::clamp(currentScale + step, 0.3f, 4.0f);
            playLayer->setScale(newScale);
        }
        return true;
    }
};

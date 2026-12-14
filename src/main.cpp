#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/CCMouseDispatcher.hpp>
#include <Geode/modify/CCTouchDispatcher.hpp>
#include <algorithm>

using namespace geode::prelude;

static bool s_isDragging = false;
static CCPoint s_lastTouchPos = {0.f, 0.f};

bool isPauseOpen() {
    if (auto scene = CCDirector::sharedDirector()->getRunningScene()) {
        return scene->getChildByType<PauseLayer>(0) != nullptr;
    }
    return false;
}

class $modify(ZoomMouseDispatcher, cocos2d::CCMouseDispatcher) {
    bool dispatchScrollMSG(float y, float x) {
        if (auto playLayer = PlayLayer::get()) {
            if (isPauseOpen()) {
                float currentScale = playLayer->getScale();
                // В Windows y < 0 обычно означает прокрутку вверх (приближение)
                float step = (y < 0) ? 0.15f : -0.15f;
                float newScale = std::clamp(currentScale + step, 0.25f, 5.0f);
                playLayer->setScale(newScale);
                return true;
            }
        }
        return CCMouseDispatcher::dispatchScrollMSG(y, x);
    }
};

class $modify(DragTouchDispatcher, cocos2d::CCTouchDispatcher) {
    void touches(CCSet* touches, CCEvent* event, unsigned int index) {
        if (auto playLayer = PlayLayer::get()) {
            if (isPauseOpen() && touches && touches->count() > 0) {
                auto touch = static_cast<CCTouch*>(touches->anyObject());
                if (touch) {
                    CCPoint pos = touch->getLocation();
                    if (index == CCTOUCHBEGAN) {
                        s_isDragging = true;
                        s_lastTouchPos = pos;
                    } else if (index == CCTOUCHMOVED && s_isDragging) {
                        CCPoint delta = pos - s_lastTouchPos;
                        playLayer->setPosition(playLayer->getPosition() + delta);
                        s_lastTouchPos = pos;
                    } else if (index == CCTOUCHENDED || index == CCTOUCHCANCELLED) {
                        s_isDragging = false;
                    }
                }
            }
        }
        CCTouchDispatcher::touches(touches, event, index);
    }
};

class $modify(ResetZoomPauseLayer, PauseLayer) {
    void onResume(CCObject* sender) {
        if (auto playLayer = PlayLayer::get()) {
            playLayer->setScale(1.0f);
            playLayer->setPosition({0.f, 0.f});
        }
        s_isDragging = false;
        PauseLayer::onResume(sender);
    }

    void onRestart(CCObject* sender) {
        if (auto playLayer = PlayLayer::get()) {
            playLayer->setScale(1.0f);
            playLayer->setPosition({0.f, 0.f});
        }
        s_isDragging = false;
        PauseLayer::onRestart(sender);
    }
};

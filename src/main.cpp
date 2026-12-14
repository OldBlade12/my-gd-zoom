#include <Geode/Geode.hpp>
#include <Geode/modify/PauseLayer.hpp>
#include <Geode/modify/CCMouseDispatcher.hpp>
#include <Geode/modify/CCTouchDispatcher.hpp>
#include <Geode/modify/CCKeyboardDispatcher.hpp>
#include <algorithm>

using namespace geode::prelude;

static bool s_isDragging = false;
static CCPoint s_lastTouchPos = {0.f, 0.f};

PauseLayer* getPauseLayer() {
    if (auto scene = CCDirector::sharedDirector()->getRunningScene()) {
        return scene->getChildByType<PauseLayer>(0);
    }
    return nullptr;
}

void resetCamera(PlayLayer* playLayer) {
    if (playLayer) {
        playLayer->setScale(1.0f);
        playLayer->setPosition({0.f, 0.f});
    }
    s_isDragging = false;
}

class $modify(ZoomMouseDispatcher, cocos2d::CCMouseDispatcher) {
    bool dispatchScrollMSG(float y, float x) {
        auto playLayer = PlayLayer::get();
        auto pauseLayer = getPauseLayer();

        if (playLayer && pauseLayer) {
            float currentScale = playLayer->getScale();
            // Плавный процентный шаг, чтобы на большом увеличении зум не замедлялся
            float factor = (y < 0) ? 1.15f : (1.0f / 1.15f);
            float newScale = std::max(1.0f, currentScale * factor);

            // Если почти докрутили до исходного размера — примагничиваем к 1.0
            if (newScale <= 1.02f) {
                newScale = 1.0f;
                playLayer->setPosition({0.f, 0.f});
                pauseLayer->setVisible(true);
            } else {
                pauseLayer->setVisible(false);
            }

            playLayer->setScale(newScale);
            return true;
        }
        return CCMouseDispatcher::dispatchScrollMSG(y, x);
    }
};

class $modify(DragTouchDispatcher, cocos2d::CCTouchDispatcher) {
    void touches(CCSet* touches, CCEvent* event, unsigned int index) {
        auto playLayer = PlayLayer::get();
        auto pauseLayer = getPauseLayer();

        // Двигаем камеру только когда включён зум (меню скрыто)
        if (playLayer && pauseLayer && playLayer->getScale() > 1.0f && touches && touches->count() > 0) {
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
            return; // Блокируем случайные нажатия по скрытым кнопкам паузы во время перетаскивания
        }
        CCTouchDispatcher::touches(touches, event, index);
    }
};

class $modify(ZoomKeyboardDispatcher, cocos2d::CCKeyboardDispatcher) {
    bool dispatchKeyboardMSG(enumKeyCodes key, bool down, bool repeat) {
        if (down && !repeat && key == KEY_Space) {
            auto playLayer = PlayLayer::get();
            auto pauseLayer = getPauseLayer();
            if (playLayer && pauseLayer) {
                resetCamera(playLayer);
                pauseLayer->setVisible(true);
                pauseLayer->onResume(nullptr);
                return true;
            }
        }
        return CCKeyboardDispatcher::dispatchKeyboardMSG(key, down, repeat);
    }
};

class $modify(ResetZoomPauseLayer, PauseLayer) {
    void onResume(CCObject* sender) {
        resetCamera(PlayLayer::get());
        this->setVisible(true);
        PauseLayer::onResume(sender);
    }

    void onRestart(CCObject* sender) {
        resetCamera(PlayLayer::get());
        this->setVisible(true);
        PauseLayer::onRestart(sender);
    }
};

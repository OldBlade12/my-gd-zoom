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

// Жестко удерживаем камеру внутри видимых границ окна, чтобы не появлялись черные поля
void clampCameraPosition(PlayLayer* playLayer) {
    if (!playLayer) return;

    float scale = playLayer->getScale();
    if (scale <= 1.0f) {
        playLayer->setPosition({0.f, 0.f});
        return;
    }

    CCSize winSize = CCDirector::sharedDirector()->getWinSize();
    CCPoint anchor = playLayer->getAnchorPoint();

    // Учитываем стандартный anchorPoint слоя в Cocos2d (обычно {0.5, 0.5})
    float minX = winSize.width * (1.0f - anchor.x * (1.0f - scale)) - winSize.width * scale;
    float maxX = winSize.width * anchor.x * (scale - 1.0f);

    float minY = winSize.height * (1.0f - anchor.y * (1.0f - scale)) - winSize.height * scale;
    float maxY = winSize.height * anchor.y * (scale - 1.0f);

    CCPoint pos = playLayer->getPosition();
    pos.x = std::clamp(pos.x, minX, maxX);
    pos.y = std::clamp(pos.y, minY, maxY);

    playLayer->setPosition(pos);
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
            float factor = (y < 0) ? 1.2f : (1.0f / 1.2f);
            float newScale = std::max(1.0f, currentScale * factor);

            if (newScale <= 1.02f) {
                newScale = 1.0f;
                playLayer->setScale(1.0f);
                playLayer->setPosition({0.f, 0.f});
                pauseLayer->setVisible(true);
            } else {
                CCPoint mousePos = getMousePos();
                CCPoint localPoint = playLayer->convertToNodeSpace(mousePos);

                playLayer->setScale(newScale);

                CCPoint newWorldPoint = playLayer->convertToWorldSpace(localPoint);
                CCPoint diff = mousePos - newWorldPoint;
                playLayer->setPosition(playLayer->getPosition() + diff);

                // Не даем вытащить черные края при раззуме в другом углу экрана
                clampCameraPosition(playLayer);

                pauseLayer->setVisible(false);
            }

            return true;
        }
        return CCMouseDispatcher::dispatchScrollMSG(y, x);
    }
};

class $modify(DragTouchDispatcher, cocos2d::CCTouchDispatcher) {
    void touches(CCSet* touches, CCEvent* event, unsigned int index) {
        auto playLayer = PlayLayer::get();
        auto pauseLayer = getPauseLayer();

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
                    // Не даем перетащить уровень за черные границы окна
                    clampCameraPosition(playLayer);
                    s_lastTouchPos = pos;
                } else if (index == CCTOUCHENDED || index == CCTOUCHCANCELLED) {
                    s_isDragging = false;
                }
            }
            return;
        }
        CCTouchDispatcher::touches(touches, event, index);
    }
};

class $modify(ZoomKeyboardDispatcher, cocos2d::CCKeyboardDispatcher) {
    bool dispatchKeyboardMSG(enumKeyCodes key, bool down, bool repeat, double timestamp) {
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
        return CCKeyboardDispatcher::dispatchKeyboardMSG(key, down, repeat, timestamp);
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

#include "axmol.h"
#include "ui/CocosGUI.h"
#include <algorithm>
#include <string>

USING_NS_AX;
using namespace ax::ui;

class OmniumEditorScene : public Scene
{
public:
    CREATE_FUNC(OmniumEditorScene);

    bool init() override
    {
        if (!Scene::init())
            return false;

        auto visibleSize = _director->getVisibleSize();
        auto origin      = _director->getVisibleOrigin();

        auto bg = LayerColor::create(Color4B(24, 24, 30, 255), visibleSize.width, visibleSize.height);
        bg->setPosition(origin);
        this->addChild(bg);

        buildToolbar(visibleSize.width, visibleSize.height, origin);
        buildEditorArea(visibleSize.width, visibleSize.height, origin);
        buildStatusBar(visibleSize.width, origin);

        setStatus("OMNIUM Ready | Dir: " + FileUtils::getInstance()->getWritablePath(), Color3B(160, 220, 160));
        updateMetrics();

        return true;
    }

private:
    void buildToolbar(float width, float height, const Vec2& origin)
    {
        float barH = 56.0f;
        float barY = origin.y + height - barH;

        auto bar = LayerColor::create(Color4B(34, 34, 44, 255), width, barH);
        bar->setPosition(Vec2(origin.x, barY));
        this->addChild(bar, 1);

        auto title = Label::createWithSystemFont("OMNIUM", "Arial", 22);
        title->setColor(Color3B(100, 180, 255));
        title->setAnchorPoint(Vec2(0, 0.5f));
        title->setPosition(Vec2(origin.x + 16, barY + barH * 0.5f));
        this->addChild(title, 2);

        auto makeBtn = [&](const std::string& label, float x, float w, const std::function<void()>& cb, Color4B bgCol = Color4B(55, 55, 72, 255)) {
            auto btn = Button::create();
            btn->setTitleText(label);
            btn->setTitleFontSize(14);
            btn->setTitleColor(Color3B::WHITE);
            btn->ignoreContentAdaptWithSize(false);
            btn->setContentSize(Size(w, 34));
            btn->setPosition(Vec2(origin.x + x, barY + barH * 0.5f));

            auto btnBg = LayerColor::create(bgCol, w, 34);
            btn->addChild(btnBg, -1);

            btn->addClickEventListener([cb](Object*) { cb(); });
            this->addChild(btn, 2);
        };

        makeBtn("New",    160, 56, [this]() { onNewFile(); });
        makeBtn("Open",   224, 62, [this]() { onOpenFile(); });
        makeBtn("Save",   294, 62, [this]() { onSaveFile(); }, Color4B(46, 125, 90, 255));
        makeBtn("Export", 364, 72, [this]() { onExportCustom(); }, Color4B(60, 100, 175, 255));
        makeBtn("Clear",  444, 62, [this]() { onClearText(); }, Color4B(140, 55, 55, 255));

        auto nameLabel = Label::createWithSystemFont("File:", "Arial", 13);
        nameLabel->setColor(Color3B(180, 180, 195));
        nameLabel->setPosition(Vec2(origin.x + width - 295, barY + barH * 0.5f));
        this->addChild(nameLabel, 2);

        _filenameField = TextField::create("untitled", "Arial", 14);
        _filenameField->setString(_currentFilename);
        _filenameField->setTextColor(Color4B::WHITE);
        _filenameField->setPlaceHolderColor(Color4B(120, 120, 140, 255));
        _filenameField->setAnchorPoint(Vec2(0, 0.5f));
        _filenameField->setPosition(Vec2(origin.x + width - 270, barY + barH * 0.5f));
        this->addChild(_filenameField, 2);

        auto extLabel = Label::createWithSystemFont("Ext:", "Arial", 13);
        extLabel->setColor(Color3B(180, 180, 195));
        extLabel->setPosition(Vec2(origin.x + width - 115, barY + barH * 0.5f));
        this->addChild(extLabel, 2);

        _extensionField = TextField::create(".omni", "Arial", 14);
        _extensionField->setString(_currentExtension);
        _extensionField->setTextColor(Color4B(120, 220, 255, 255));
        _extensionField->setPlaceHolderColor(Color4B(120, 120, 140, 255));
        _extensionField->setAnchorPoint(Vec2(0, 0.5f));
        _extensionField->setPosition(Vec2(origin.x + width - 92, barY + barH * 0.5f));
        this->addChild(_extensionField, 2);
    }

    void buildEditorArea(float width, float height, const Vec2& origin)
    {
        float topPad = 64.0f;
        float botPad = 38.0f;
        float edW    = width - 24.0f;
        float edH    = height - topPad - botPad;

        auto edBg = LayerColor::create(Color4B(18, 18, 22, 255), edW, edH);
        edBg->setPosition(Vec2(origin.x + 12, origin.y + botPad));
        this->addChild(edBg, 1);

        _editorField = TextField::create("Start typing your document, code, or custom format here...", "Arial", 18);
        _editorField->ignoreContentAdaptWithSize(false);
        _editorField->setContentSize(Size(edW - 24, edH - 24));
        _editorField->setTextHorizontalAlignment(TextHAlignment::LEFT);
        _editorField->setTextVerticalAlignment(TextVAlignment::TOP);
        _editorField->setTextColor(Color4B(235, 235, 245, 255));
        _editorField->setPlaceHolderColor(Color4B(95, 95, 115, 255));
        _editorField->setCursorEnabled(true);
        _editorField->setAnchorPoint(Vec2(0, 1));
        _editorField->setPosition(Vec2(origin.x + 24, origin.y + botPad + edH - 12));

        _editorField->addEventListener([this](Object*, TextField::EventType event) {
            if (event == TextField::EventType::INSERT_TEXT || event == TextField::EventType::DELETE_BACKWARD)
                updateMetrics();
        });

        this->addChild(_editorField, 2);
    }

    void buildStatusBar(float width, const Vec2& origin)
    {
        float barH = 30.0f;
        auto bar   = LayerColor::create(Color4B(34, 34, 44, 255), width, barH);
        bar->setPosition(Vec2(origin.x, origin.y));
        this->addChild(bar, 1);

        _statusLabel = Label::createWithSystemFont("Ready", "Arial", 12);
        _statusLabel->setAnchorPoint(Vec2(0, 0.5f));
        _statusLabel->setPosition(Vec2(origin.x + 14, origin.y + barH * 0.5f));
        this->addChild(_statusLabel, 2);

        _metricsLabel = Label::createWithSystemFont("0 chars | 1 line", "Arial", 12);
        _metricsLabel->setColor(Color3B(180, 180, 200));
        _metricsLabel->setAnchorPoint(Vec2(1, 0.5f));
        _metricsLabel->setPosition(Vec2(origin.x + width - 14, origin.y + barH * 0.5f));
        this->addChild(_metricsLabel, 2);
    }

    std::string getFullPath(const std::string& filename) const
    {
        std::string ext = _extensionField ? std::string(_extensionField->getString()) : _currentExtension;
        if (!ext.empty() && ext[0] != '.') ext = "." + ext;
        if (ext.empty()) ext = ".txt";

        std::string base = filename.empty() ? "untitled" : filename;
        return FileUtils::getInstance()->getWritablePath() + base + ext;
    }

    void onNewFile()
    {
        _editorField->setString("");
        _currentFilename = "untitled";
        _filenameField->setString(_currentFilename);
        updateMetrics();
        setStatus("Created new buffer.", Color3B(160, 200, 255));
    }

    void onClearText()
    {
        _editorField->setString("");
        updateMetrics();
        setStatus("Editor cleared.", Color3B(255, 200, 120));
    }

    void onSaveFile()
    {
        std::string path = getFullPath(std::string(_filenameField->getString()));
        if (FileUtils::getInstance()->writeStringToFile(std::string(_editorField->getString()), path))
            setStatus("Saved: " + path, Color3B(120, 240, 140));
        else
            setStatus("Save FAILED: " + path, Color3B(255, 110, 110));
    }

    void onOpenFile()
    {
        std::string path = getFullPath(std::string(_filenameField->getString()));
        if (!FileUtils::getInstance()->isFileExist(path))
        {
            setStatus("File not found: " + path, Color3B(255, 160, 100));
            return;
        }
        _editorField->setString(FileUtils::getInstance()->getStringFromFile(path));
        updateMetrics();
        setStatus("Opened: " + path, Color3B(140, 220, 255));
    }

    void onExportCustom()
    {
        std::string name = std::string(_filenameField->getString());
        std::string ext  = std::string(_extensionField->getString());
        if (!ext.empty() && ext[0] != '.') ext = "." + ext;

        std::string path = FileUtils::getInstance()->getWritablePath() + (name.empty() ? "export" : name) + ext;
        std::string data = std::string(_editorField->getString());
        if (ext == ".omni")
            data = "[OMNIUM_FORMAT_V1]\n" + data;

        if (FileUtils::getInstance()->writeStringToFile(data, path))
            setStatus("Exported (" + ext + "): " + path, Color3B(120, 240, 200));
        else
            setStatus("Export FAILED: " + path, Color3B(255, 110, 110));
    }

    void setStatus(const std::string& message, const Color3B& color = Color3B::WHITE)
    {
        if (_statusLabel)
        {
            _statusLabel->setString(message);
            _statusLabel->setColor(color);
        }
    }

    void updateMetrics()
    {
        if (!_editorField || !_metricsLabel) return;
        std::string text = std::string(_editorField->getString());
        size_t lines     = 1 + std::count(text.begin(), text.end(), '\n');
        _metricsLabel->setString(std::to_string(text.size()) + " chars | " + std::to_string(lines) + " line" + (lines == 1 ? "" : "s"));
    }

    TextField* _editorField    = nullptr;
    TextField* _filenameField  = nullptr;
    TextField* _extensionField = nullptr;
    Label*     _statusLabel    = nullptr;
    Label*     _metricsLabel   = nullptr;

    std::string _currentFilename  = "untitled";
    std::string _currentExtension = ".omni";
};

class AppDelegate : private Application
{
public:
    void initGfxContextAttrs() override
    {
        GfxContextAttrs gfxContextAttrs = {8, 8, 8, 8, 24, 8, 0};
        RenderView::setGfxContextAttrs(gfxContextAttrs);
    }

    bool applicationDidFinishLaunching() override
    {
        auto director   = Director::getInstance();
        auto renderView = director->getRenderView();
        if (!renderView)
        {
#if (AX_TARGET_PLATFORM == AX_PLATFORM_WIN32) || (AX_TARGET_PLATFORM == AX_PLATFORM_MAC) || (AX_TARGET_PLATFORM == AX_PLATFORM_LINUX)
            renderView = RenderViewImpl::createWithRect("OMNIUM Text Editor", Rect(0, 0, 1280, 720));
#else
            renderView = RenderViewImpl::create("OMNIUM Text Editor");
#endif
            director->setRenderView(renderView);
        }

        director->setAnimationInterval(1.0f / 60);
        renderView->setDesignResolutionSize(1280, 720, ResolutionPolicy::SHOW_ALL);

        director->runWithScene(OmniumEditorScene::create());
        return true;
    }

    void applicationDidEnterBackground() override { Director::getInstance()->stopAnimation(); }
    void applicationWillEnterForeground() override { Director::getInstance()->startAnimation(); }
};

#if (AX_TARGET_PLATFORM == AX_PLATFORM_WIN32)
int WINAPI _tWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPTSTR lpCmdLine, int nCmdShow)
{
    AppDelegate app;
    return Application::getInstance()->run();
}
#endif

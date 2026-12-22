#include "WindowHelper.h"
#include "../LSTG/Global.h"
#include "../LSTG/LogSystem.h"
#include "../LSTG/Renderer.h"
#include "renderer/backend/gfx/DeviceGFX.h"
#include <cmath>
#include <limits>

#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
#include "../runtime-src/proj.win32/WindowHelperWin32.h"
#elif CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID
#include "platform/android/jni/JniHelper.h"
#endif

using namespace std;
using namespace lstg;
using namespace cc;

#if CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID
namespace
{
	constexpr const char* androidHostClass = "org/cocos/lib/CocosEngine";

	class WindowHelperAndroid : public WindowHelper
	{
	public:
		Size getSize() override
		{
			const auto view = dynamic_cast<RenderViewImpl*>(Director::getInstance()->getRenderView());
			return view ? view->getNativeSurfaceSize() : Size{};
		}


		float getDpiScale() override
		{
			const int dpi = JniHelper::callStaticIntMethod(androidHostClass, "getDPI");
			return dpi > 0 ? float(dpi) / 160.0f : 1.0f;
		}

		bool isVisible() override
		{
			const auto size = getSize();
			return size.width > 0 && size.height > 0
				&& JniHelper::callStaticBooleanMethod(androidHostClass, "isWindowVisible");
		}

		void setClipboardString(const std::string& s) override
		{
			JniHelper::callStaticVoidMethod(androidHostClass, "setClipboardString", s);
		}

		std::string getClipboardString() override
		{
			return JniHelper::callStaticStringMethod(androidHostClass, "getClipboardString");
		}

		bool supportsOperation(const std::string& operation) override
		{
			return operation == "supportsOperation" || operation == "setDesignResolution"
				|| operation == "getSize"
				|| operation == "getDpiScale" || operation == "isVisible"
				|| operation == "setClipboardString" || operation == "getClipboardString";
		}
	};
}
#endif

WindowHelper* WindowHelper::getInstance()
{
#if CC_TARGET_PLATFORM == CC_PLATFORM_WIN32
	auto view = dynamic_cast<RenderViewImpl*>(Director::getInstance()->getRenderView());
	CC_ASSERT(view);
	static WindowHelperWin32 instance(
		view,
		view->getWin32Window());
#elif (CC_TARGET_PLATFORM == CC_PLATFORM_MAC)||(CC_TARGET_PLATFORM == CC_PLATFORM_LINUX)
	auto view = dynamic_cast<RenderViewImpl*>(Director::getInstance()->getRenderView());
	assert(view);
	static WindowHelperDesktop instance(view);
#elif CC_TARGET_PLATFORM == CC_PLATFORM_ANDROID
	static WindowHelperAndroid instance;
#else
	static WindowHelper instance;
#endif
	return &instance;
}

#ifdef CC_PLATFORM_PC

WindowHelperDesktop::WindowHelperDesktop(RenderViewImpl* view): view(view)
{
	cur_arrow = glfwCreateStandardCursor(GLFW_ARROW_CURSOR);
	cur_ibeam = glfwCreateStandardCursor(GLFW_IBEAM_CURSOR);
	cur_crosshair = glfwCreateStandardCursor(GLFW_CROSSHAIR_CURSOR);
	cur_hand = glfwCreateStandardCursor(GLFW_HAND_CURSOR);
	cur_hresize = glfwCreateStandardCursor(GLFW_HRESIZE_CURSOR);
	cur_vresize = glfwCreateStandardCursor(GLFW_VRESIZE_CURSOR);
}

WindowHelperDesktop* WindowHelperDesktop::getInstance()
{
	return dynamic_cast<WindowHelperDesktop*>(WindowHelper::getInstance());
}

bool WindowHelperDesktop::supportsOperation(const std::string& operation)
{
	return operation == "supportsOperation" || operation == "setDesignResolution"
		|| operation == "setVsync" || operation == "isVsync" || operation == "operate"
		|| operation == "setClipboardString" || operation == "getClipboardString"
		|| operation == "hint" || operation == "resetHint"
		|| operation == "setTitle" || operation == "getTitle"
		|| operation == "setPosition" || operation == "getPosition"
		|| operation == "setVisible" || operation == "isVisible"
		|| operation == "setCursorVisible" || operation == "isCursorVisible"
		|| operation == "setSize" || operation == "getSize"
		|| operation == "setFullscreen" || operation == "isFullscreen"
		|| operation == "moveToCenter" || operation == "setCustomCursor"
		|| operation == "setDefaultCursor" || operation == "setStandardCursor"
		|| operation == "getDpiScale"
		|| operation == "enumDisplayResolution";
}

void WindowHelperDesktop::setTitle(const std::string& s)
{
	title = s;
	glfwSetWindowTitle(getWindow(), s.c_str());
}

std::string WindowHelperDesktop::getTitle()
{
	return title;
}

void WindowHelperDesktop::setPosition(const Vec2& p)
{
	glfwSetWindowPos(getWindow(), p.x, p.y);
}

Vec2 WindowHelperDesktop::getPosition()
{
	int x, y;
	glfwGetWindowPos(getWindow(), &x, &y);
	return {float(x), float(y)};
}

void WindowHelperDesktop::setVisible(bool b)
{
	if (b)
		operate(SHOW);
	else
		operate(HIDE);
	visible = b;
}

bool WindowHelperDesktop::isVisible()
{
	return visible;
}

void WindowHelperDesktop::setCursorVisible(bool b)
{
	view->setCursorVisible(b);
	cursorVisible = b;
}

bool WindowHelperDesktop::isCursorVisible()
{
	return cursorVisible;
}

void WindowHelperDesktop::setSize(const Size& size)
{
	//if (!isFullscreen()){
	view->setWindowed(size.width, size.height);
	//}else
	//	view->setFrameSize(size.width, size.height);
}

Size WindowHelperDesktop::getSize()
{
	return view->getFrameSize();
}

void WindowHelperDesktop::setFullscreen(bool exclusive)
{
	view->setFullscreen(exclusive);
}

bool WindowHelperDesktop::isFullscreen()
{
	return view->isFullscreen();
}

void WindowHelperDesktop::setVsync(bool b)
{
	LRR.setVsync(b);
}

bool WindowHelperDesktop::isVsync()
{
	return backend::DeviceGFX::getInstance()->getVsync();
}

void WindowHelperDesktop::setVideoMode(VideoMode v)
{
	if (v.windowed)
	{
		setSize(Size(v.width, v.height));
	}
	else
	{
		setFullscreen();
	}
	setVsync(v.vsync);
}

WindowHelperDesktop::VideoMode WindowHelperDesktop::getVideoMode()
{
	const auto size = getSize();
	return { int(size.width), int(size.height), !isFullscreen(), isVsync() };
}

void WindowHelperDesktop::moveToCenter()
{
	view->centerWindowOnDisplay();
}

void WindowHelperDesktop::operate(Operation op)
{
	switch (op)
	{
	case SHOW:
		glfwShowWindow(getWindow());
		break;
	case HIDE:
		glfwHideWindow(getWindow());
		break;
	case FOCUS:
		glfwFocusWindow(getWindow());
		break;
	case ICONIFY:
		glfwIconifyWindow(getWindow());
		break;
	case RESTORE:
		glfwRestoreWindow(getWindow());
		break;
	case MAXIMIZE:
		glfwMaximizeWindow(getWindow());
		break;
	default:;
	}
}

void WindowHelperDesktop::setClipboardString(const std::string& s)
{
	glfwSetClipboardString(getWindow(), s.c_str());
}

std::string WindowHelperDesktop::getClipboardString()
{
	return glfwGetClipboardString(getWindow());
}

void WindowHelperDesktop::hint(int hint, int value)
{
    // glfwInit is required
	glfwInit();
	glfwWindowHint(hint, value);
}

void WindowHelperDesktop::resetHint()
{
	glfwDefaultWindowHints();
}

void WindowHelperDesktop::setCustomCursor(const std::string& filename, const Vec2& hotspot)
{
	if (cur_cunstom) {
		glfwDestroyCursor(cur_cunstom);
		cur_cunstom = nullptr;
	}
	cc::IntrusivePtr ccImage{new (std::nothrow) Image()};
	if (ccImage && ccImage->initWithImageFile(filename)) {
		GLFWimage image;
		image.width = ccImage->getWidth();
		image.height = ccImage->getHeight();
		image.pixels = ccImage->getData();
		cur_cunstom = glfwCreateCursor(
			&image, (int)(hotspot.x * image.width), (int)((1.0f - hotspot.y) * image.height));
		if (cur_cunstom) {
			glfwSetCursor(getWindow(), cur_cunstom);
			curType = CUSTOM;
		}
	}
}

void WindowHelperDesktop::setDefaultCursor()
{
	setStandardCursor(ARROW);
}

void WindowHelperDesktop::setStandardCursor(CursorType type)
{
	if (curType == type)
		return;
	curType = type;
	switch (type) {
	case ARROW: glfwSetCursor(getWindow(), cur_arrow); break;
	case IBEAM: glfwSetCursor(getWindow(), cur_ibeam); break;
	case CROSSHAIR: glfwSetCursor(getWindow(), cur_crosshair); break;
	case HAND: glfwSetCursor(getWindow(), cur_hand); break;
	case HRESIZE: glfwSetCursor(getWindow(), cur_hresize); break;
	case VRESIZE: glfwSetCursor(getWindow(), cur_vresize); break;
	case CUSTOM: break;
	default: ;
	}
}

float WindowHelperDesktop::getDpiScale()
{
	float xscale = 1;
	float yscale = 1;
	glfwGetWindowContentScale(getWindow(), &xscale, &yscale);
	return (xscale + yscale) / 2;
}

std::vector<cc::Vec2> WindowHelperDesktop::enumDisplayResolution()
{
	std::vector<cc::Vec2> res{};
	auto current = view->getCurrentDisplayInfo();
	GLFWmonitor* monitor = current ? RenderViewImpl::resolveDisplayMonitor(current->id) : nullptr;
	if (!monitor)
		return res;
	int count = 0;
	const GLFWvidmode* modes = glfwGetVideoModes(monitor, &count);
	for (int i = 0; i < count; i++)
	{
		const auto& mode = modes[i];
		bool duplicate = false;
		for (const auto& r : res)
		{
			if (int(r.x) == mode.width && int(r.y) == mode.height)
			{
				duplicate = true;
				break;
			}
		}
		if (duplicate)
			continue;
		res.emplace_back(float(mode.width), float(mode.height));
	}
	return res;
}

GLFWwindow* WindowHelperDesktop::getWindow()
{
	return view->getWindow();
}

#endif // CC_PLATFORM_PC

cc::IntrusivePtr<MonitorHelper> MonitorHelper::getByDisplayId(cc::DisplayId id)
{
#ifdef CC_PLATFORM_PC
    if (RenderViewImpl::resolveDisplayMonitor(id))
        return cc::IntrusivePtr<MonitorHelper>{new MonitorHelperDesktop(id)};
#endif
    return nullptr;
}

#ifdef CC_PLATFORM_PC
bool MonitorHelperDesktop::isValid() { return RenderViewImpl::resolveDisplayMonitor(id) != nullptr; }

cc::Vec2 MonitorHelperDesktop::getPosition()
{
	auto handle = RenderViewImpl::resolveDisplayMonitor(id);
	if (!handle) return {};
	int x = 0;
	int y = 0;
	glfwGetMonitorPos(handle, &x, &y);
	return { float(x),float(y) };
}

cc::Rect MonitorHelperDesktop::getWorkarea()
{
	auto handle = RenderViewImpl::resolveDisplayMonitor(id);
	if (!handle) return {};
	int x = 0;
	int y = 0;
	int w = 0;
	int h = 0;
	glfwGetMonitorWorkarea(handle, &x, &y, &w, &h);
	return { float(x),float(y),float(w),float(h) };
}

cc::Vec2 MonitorHelperDesktop::getPhysicalSize()
{
	auto handle = RenderViewImpl::resolveDisplayMonitor(id);
	if (!handle) return {};
	int w = 0;
	int h = 0;
	glfwGetMonitorPhysicalSize(handle, &w, &h);
	return { float(w),float(h) };
}

cc::Vec2 MonitorHelperDesktop::getContentScale()
{
	auto handle = RenderViewImpl::resolveDisplayMonitor(id);
	if (!handle) return {};
	float x = 0;
	float y = 0;
	glfwGetMonitorContentScale(handle, &x, &y);
	return { x,y };
}

std::string MonitorHelperDesktop::getName()
{
	auto handle = RenderViewImpl::resolveDisplayMonitor(id);
	if (!handle) return {};
	const auto s = glfwGetMonitorName(handle);
	return s ? s : "";
}

std::vector<MonitorHelper::VideoMode> MonitorHelperDesktop::getVideoModes()
{
	auto handle = RenderViewImpl::resolveDisplayMonitor(id);
	if (!handle) return {};
	std::vector<VideoMode> ret;
	int count = 0;
	const auto arr = glfwGetVideoModes(handle, &count);
	for (int i = 0; i < count; ++i)
	{
		auto& v = arr[i];
		ret.emplace_back(VideoMode{ v.width,v.height,v.redBits,v.greenBits,v.blueBits,v.refreshRate });
	}
	return ret;
}

MonitorHelper::VideoMode MonitorHelperDesktop::getCurrentVideoMode()
{
	auto handle = RenderViewImpl::resolveDisplayMonitor(id);
	if (!handle) return {};
	const auto v = glfwGetVideoMode(handle);
	if (!v)
		return {};
	return { v->width,v->height,v->redBits,v->greenBits,v->blueBits,v->refreshRate };
}

void MonitorHelperDesktop::setGamma(float gamma)
{
	if (!std::isfinite(gamma) || gamma <= 0.f) return;
	auto handle = RenderViewImpl::resolveDisplayMonitor(id);
	if (!handle) return;
	glfwSetGamma(handle, gamma);
}

MonitorHelper::GammaRamp MonitorHelperDesktop::getGammaRamp()
{
	auto handle = RenderViewImpl::resolveDisplayMonitor(id);
	if (!handle) return {};
	const auto ramp = glfwGetGammaRamp(handle);
	if (!ramp || !ramp->size || !ramp->red || !ramp->green || !ramp->blue)
		return {};
	GammaRamp v;
	v[0].assign(ramp->red, ramp->red + ramp->size);
	v[1].assign(ramp->green, ramp->green + ramp->size);
	v[2].assign(ramp->blue, ramp->blue + ramp->size);
	return v;
}

void MonitorHelperDesktop::setGammaRamp(const GammaRamp& ramp)
{
	auto handle = RenderViewImpl::resolveDisplayMonitor(id);
	if (!handle) return;
	const auto size = std::min({ ramp[0].size(),ramp[1].size(),ramp[2].size() });
	if (!size || size > std::numeric_limits<unsigned int>::max()) return;
	const GLFWgammaramp v = {
		const_cast<unsigned short*>(ramp[0].data()),
		const_cast<unsigned short*>(ramp[1].data()),
		const_cast<unsigned short*>(ramp[2].data()),
		(unsigned int)size
	};
	glfwSetGammaRamp(handle, &v);
}

#endif

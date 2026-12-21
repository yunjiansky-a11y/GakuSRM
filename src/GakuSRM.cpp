// GakuSRM — GakuLoader scene model manager panel page.
// Independent IL2CPP scene scan (FindObjectsOfType(Type, includeInactive)),
// naming-rule based folder tree, hide/restore via GameObject.SetActive.

#include <charconv>
#include "GakuPlugin.h"
#include "GakuPluginMetadata.h"
#include "GakuWebPanel.h"
#include "GakuSRMResource.h"
#include "GakuSRMAssets.h"
#include "imgui.h"

#include <windows.h>
#include <winhttp.h>
#include <shellapi.h>
#include <filesystem>
#include <fstream>
#include <future>
#include <memory>
#include <optional>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <atomic>
#include <chrono>
#include <cstdarg>
#include <cstdio>
#include <map>
#include <set>
#include <algorithm>
#include <utility>
#include <cmath>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <vector>

namespace
{
	// ---------------------------------------------------------------- logging
	void Log(const char* format, ...)
	{
		static std::mutex mutex;
		std::lock_guard<std::mutex> lock(mutex);
		wchar_t dll[MAX_PATH]{};
		HMODULE module = nullptr;
		GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
			reinterpret_cast<LPCWSTR>(&Log), &module);
		GetModuleFileNameW(module, dll, MAX_PATH);
		std::wstring path(dll);
		const size_t slash = path.find_last_of(L"\\/");
		if (slash != std::wstring::npos) path.resize(slash);
		path += L"\\GakuSRM.log";
		FILE* file = _wfopen(path.c_str(), L"a");
		if (!file) return;
		SYSTEMTIME time{};
		GetLocalTime(&time);
		fprintf(file, "%02d:%02d:%02d.%03d ", time.wHour, time.wMinute, time.wSecond, time.wMilliseconds);
		va_list args;
		va_start(args, format);
		vfprintf(file, format, args);
		va_end(args);
		fputc('\n', file);
		fclose(file);
	}

	// ----------------------------------------------------------------- IL2CPP
	using fn_domain_get = void* (*)();
	using fn_domain_assemblies = void** (*)(void*, size_t*);
	using fn_assembly_image = void* (*)(void*);
	using fn_image_name = const char* (*)(void*);
	using fn_class_from_name = void* (*)(void*, const char*, const char*);
	using fn_method_from_name = void* (*)(void*, const char*, int);
	using fn_invoke = void* (*)(void*, void*, void**, void**);
	using fn_class_type = void* (*)(void*);
	using fn_type_object = void* (*)(void*);
	using fn_array_length = uintptr_t (*)(void*);
	using fn_string_new = void* (*)(const char*);
	using fn_array_new = void* (*)(void*, uintptr_t);

	struct Api
	{
		fn_class_from_name classFromName = nullptr;
		fn_method_from_name methodFromName = nullptr;
		fn_invoke invoke = nullptr;
		fn_string_new stringNew = nullptr;
		fn_array_new arrayNew = nullptr;
		fn_class_type classType = nullptr;
		fn_type_object typeObject = nullptr;
		fn_array_length arrayLength = nullptr;
		void* gameObjectClass = nullptr;
		void* gameObjectType = nullptr;
		void* findAll = nullptr;
		void* getName = nullptr;
		void* getActive = nullptr;
		void* setActive = nullptr;
		void* instanceId = nullptr;
		bool ready = false;
	};

	Api g_api;

	struct Vec3 { float x, y, z; };

	void* g_cameraClass = nullptr;
	void* g_transformClass = nullptr;
	void* g_cameraMain = nullptr;
	void* g_worldToScreen = nullptr;
	void* g_pixelWidth = nullptr;
	void* g_pixelHeight = nullptr;
	void* g_getTransform = nullptr;
	void* g_getPosition = nullptr;
	void* g_childCount = nullptr;
	void* g_parent = nullptr;
	void* g_getGameObject = nullptr;

	void* g_assetBundleClass = nullptr;
	void* g_shaderType = nullptr;
	bool g_loadFromFileArgc3 = false;
	void* g_loadFromFile = nullptr;
	bool g_loadFromMemoryArgc2 = false;
	void* g_loadFromMemory = nullptr;
	void* g_byteClass = nullptr;
	void* g_loadAsset = nullptr;
	void* g_loadAllAssets = nullptr;
	void* g_unloadBundle = nullptr;
	std::mutex g_assetMutex;


	std::set<int> g_selected;
	std::mutex g_selectedMutex;

	std::unordered_map<std::string, std::pair<std::string, std::string>> g_nameMap;

	void LoadNameMap()
	{
		wchar_t dll[MAX_PATH]{};
		HMODULE module = nullptr;
		GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
			reinterpret_cast<LPCWSTR>(&LoadNameMap), &module);
		GetModuleFileNameW(module, dll, MAX_PATH);
		std::wstring path(dll);
		const size_t slash = path.find_last_of(L"\\/");
		if (slash != std::wstring::npos) path.resize(slash + 1);
		path += L"GakuSRM_naming.tsv";
		FILE* file = _wfopen(path.c_str(), L"rb");
		if (!file) { Log("[SRM] naming map missing"); return; }
		char line[1024];
		bool header = true;
		while (fgets(line, sizeof(line), file))
		{
			if (header) { header = false; continue; }
			char* first = strchr(line, '\t');
			if (!first) continue;
			char* second = strchr(first + 1, '\t');
			if (!second) continue;
			*first = '\0';
			*second = '\0';
			std::string name(line);
			std::string category(first + 1);
			std::string label(second + 1);
			while (!label.empty() && (label.back() == '\n' || label.back() == '\r')) label.pop_back();
			if (!name.empty()) g_nameMap[name] = {category, label};
		}
		fclose(file);
		Log("[SRM] naming map entries=%zu", g_nameMap.size());
	}

	template <typename T>
	T Resolve(HMODULE module, const char* name) { return reinterpret_cast<T>(GetProcAddress(module, name)); }

	void* Invoke(void* target, void* method, void** args, bool* succeeded=nullptr)
	{
        if(succeeded)*succeeded=false;
		if (!method || !g_api.invoke) return nullptr;
        static bool first=true;
        const bool trace=std::exchange(first,false);
        if(trace) Log("[SRM] first invoke begin method=%p target=%p",method,target);
        void* exception = nullptr;
		void* result = nullptr;
		// Callers use (target, method), IL2CPP requires (MethodInfo*, object).
        try { result = g_api.invoke(method, target, args, &exception); }
		catch (...) { Log("[SRM] native exception"); return nullptr; }
		if(trace) Log("[SRM] first invoke returned exception=%p",exception);
        if (exception) {
            static ULONGLONG nextLog{};
            auto time=GetTickCount64();
            if(time>=nextLog){Log("[SRM] managed exception method=%p",method);nextLog=time+2000;}
            return nullptr;
        }
        if(succeeded)*succeeded=true;
		return result;
	}

	#include "Managed.inl"
    #include "LiveScene.inl"
    #include "LiveNames.inl"
    std::unordered_map<std::string, Root> g_assetBundles;
	namespace Picker { void Bind(void*, HMODULE, void*, void*, void*); }

	bool InitializeApi()
	{
		if (g_api.ready) return true;
		HMODULE module = GetModuleHandleA("GameAssembly.dll");
		if (!module) return false;
		fn_domain_get domainGet = Resolve<fn_domain_get>(module, "il2cpp_domain_get");
		fn_domain_assemblies domainAssemblies = Resolve<fn_domain_assemblies>(module, "il2cpp_domain_get_assemblies");
		fn_assembly_image assemblyImage = Resolve<fn_assembly_image>(module, "il2cpp_assembly_get_image");
		fn_image_name imageName = Resolve<fn_image_name>(module, "il2cpp_image_get_name");
		g_api.classFromName = Resolve<fn_class_from_name>(module, "il2cpp_class_from_name");
		g_api.methodFromName = Resolve<fn_method_from_name>(module, "il2cpp_class_get_method_from_name");
		g_api.invoke = Resolve<fn_invoke>(module, "il2cpp_runtime_invoke");
		g_api.stringNew = Resolve<fn_string_new>(module, "il2cpp_string_new");
		g_api.arrayNew = Resolve<fn_array_new>(module, "il2cpp_array_new");
		g_api.classType = Resolve<fn_class_type>(module, "il2cpp_class_get_type");
		g_api.typeObject = Resolve<fn_type_object>(module, "il2cpp_type_get_object");
		g_api.arrayLength = Resolve<fn_array_length>(module, "il2cpp_array_length");
		if (!domainGet || !domainAssemblies || !assemblyImage || !imageName || !g_api.classFromName ||
			!g_api.methodFromName || !g_api.invoke || !g_api.stringNew || !g_api.classType ||
			!g_api.typeObject || !g_api.arrayLength)
			return false;
		void* domain = domainGet();
		if (!domain) return false;
		size_t count = 0;
		void** assemblies = domainAssemblies(domain, &count);
		if (!assemblies) return false;
		void* coreImage = nullptr;
		void* bundleImage = nullptr;
		void* corlibImage = nullptr;
        void* uiImage = nullptr;void* uguiImage=nullptr;
		for (size_t i = 0; i < count; ++i)
		{
			if (!assemblies[i]) continue;
			void* image = assemblyImage(assemblies[i]);
			const char* name = image ? imageName(image) : nullptr;
			if (!name) continue;
			LiveScene::BindImage(name,image);
            if (!uguiImage && strcmp(name,"UnityEngine.UI.dll")==0) uguiImage=image;
            if (!uiImage && strcmp(name,"UnityEngine.UIModule.dll")==0) uiImage=image;
            if (!coreImage && strcmp(name, "UnityEngine.CoreModule.dll") == 0) coreImage = image;
			if (!bundleImage && strcmp(name, "UnityEngine.AssetBundleModule.dll") == 0) bundleImage = image;
			if (!corlibImage && (strcmp(name, "System.Private.CoreLib.dll") == 0 || strcmp(name, "mscorlib.dll") == 0))
				corlibImage = image;
		}
		if (!coreImage) return false;
		g_api.gameObjectClass = g_api.classFromName(coreImage, "UnityEngine", "GameObject");
		void* objectClass = g_api.classFromName(coreImage, "UnityEngine", "Object");
		if (!g_api.gameObjectClass || !objectClass) return false;
		unboxValue=Resolve<decltype(unboxValue)>(module,"il2cpp_object_unbox");
        objectClassOf=Resolve<decltype(objectClassOf)>(module,"il2cpp_object_get_class");
        classNameOf=Resolve<decltype(classNameOf)>(module,"il2cpp_class_get_name");
        aliveMethod=g_api.methodFromName(objectClass,"op_Implicit",1);
        if(!unboxValue) return false;
        findById=Exact(module,objectClass,"FindObjectFromInstanceID",{"Int32"});
        Log("[SRM] 0.4.1 method-first invoke, no GCHandle, lookup=%p",findById);
        auto componentClass=g_api.classFromName(coreImage,"UnityEngine","Component");
        LiveScene::owner=componentClass ? g_api.methodFromName(componentClass,"get_gameObject",0) : nullptr;
        LiveScene::findUnsorted=Exact(module,objectClass,"FindObjectsByType",{"Type","FindObjectsInactive","FindObjectsSortMode"});
        g_api.findAll=Exact(module,objectClass,"FindObjectsOfType",{"Type","Boolean"});
        if (!g_api.findAll) g_api.findAll=g_api.methodFromName(objectClass,"FindObjectsOfType",2);
        g_api.getName = g_api.methodFromName(objectClass, "get_name", 0);
		g_api.getActive = g_api.methodFromName(g_api.gameObjectClass, "get_activeInHierarchy", 0);
		g_api.setActive = g_api.methodFromName(g_api.gameObjectClass, "SetActive", 1);
		g_api.instanceId = g_api.methodFromName(objectClass, "GetInstanceID", 0);
		if (!g_api.findAll || !g_api.getName || !g_api.getActive || !g_api.setActive || !g_api.instanceId) return false;
		g_cameraClass = g_api.classFromName(coreImage, "UnityEngine", "Camera");
		g_transformClass = g_api.classFromName(coreImage, "UnityEngine", "Transform");
		if (g_cameraClass && g_transformClass)
		{
			g_cameraMain = g_api.methodFromName(g_cameraClass, "get_main", 0);
			g_worldToScreen = Exact(module,g_cameraClass,"WorldToScreenPoint",{"Vector3"});
			g_pixelWidth = g_api.methodFromName(g_cameraClass, "get_pixelWidth", 0);
			g_pixelHeight = g_api.methodFromName(g_cameraClass, "get_pixelHeight", 0);
			g_getTransform = g_api.methodFromName(g_api.gameObjectClass, "get_transform", 0);
			g_getPosition = g_api.methodFromName(g_transformClass, "get_position", 0);
			g_childCount = g_api.methodFromName(g_transformClass, "get_childCount", 0);
			g_parent = g_api.methodFromName(g_transformClass, "get_parent", 0);
			g_getGameObject = g_api.methodFromName(g_transformClass, "get_gameObject", 0);
		}
		if (bundleImage)
		{
			g_assetBundleClass = g_api.classFromName(bundleImage, "UnityEngine", "AssetBundle");
			void* shaderClass = g_api.classFromName(coreImage, "UnityEngine", "Shader");
			if (g_assetBundleClass && shaderClass)
			{
				g_loadFromFile = g_api.methodFromName(g_assetBundleClass, "LoadFromFile", 3);
				g_loadFromFileArgc3 = g_loadFromFile != nullptr;
				if (!g_loadFromFile) g_loadFromFile = g_api.methodFromName(g_assetBundleClass, "LoadFromFile", 1);
				g_loadFromMemory = g_api.methodFromName(g_assetBundleClass, "LoadFromMemory", 2);
				g_loadFromMemoryArgc2 = g_loadFromMemory != nullptr;
				if (!g_loadFromMemory) g_loadFromMemory = g_api.methodFromName(g_assetBundleClass, "LoadFromMemory", 1);
				if (corlibImage) g_byteClass = g_api.classFromName(corlibImage, "System", "Byte");
				g_loadAsset = g_api.methodFromName(g_assetBundleClass, "LoadAsset", 2);
				g_loadAllAssets = g_api.methodFromName(g_assetBundleClass, "LoadAllAssets", 1);
				g_unloadBundle = g_api.methodFromName(g_assetBundleClass, "Unload", 1);
				g_shaderType = g_api.typeObject(g_api.classType(shaderClass));
			}
			const bool canLoad = g_loadFromFile || (g_loadFromMemory && g_api.arrayNew && g_byteClass);
			Log("[SRM] assets ready=%d loadFromFile=%p loadFromMemory=%p(argc2=%d) byteClass=%p loadAsset=%p loadAll=%p",
				canLoad && g_shaderType ? 1 : 0, g_loadFromFile, g_loadFromMemory, g_loadFromMemoryArgc2 ? 1 : 0,
				g_byteClass, g_loadAsset, g_loadAllAssets);
		}
		Picker::Bind(coreImage,module,uiImage,corlibImage,uguiImage);
		g_api.gameObjectType = g_api.typeObject(g_api.classType(g_api.gameObjectClass));
		g_api.ready = g_api.gameObjectType != nullptr;
		Log("[SRM] api ready=%d findAll=%p", g_api.ready ? 1 : 0, g_api.findAll);
		return g_api.ready;
	}

	std::string GetName(void* object)
	{
		if (!object || !g_api.getName) return {};
		void* result=Invoke(object,g_api.getName,nullptr);
		if (!result) return {};
		const int length = *reinterpret_cast<int*>(static_cast<char*>(result) + 0x10);
		const wchar_t* chars = reinterpret_cast<const wchar_t*>(static_cast<char*>(result) + 0x14);
		if (length <= 0 || !chars) return {};
		const int bytes = WideCharToMultiByte(CP_UTF8, 0, chars, length, nullptr, 0, nullptr, nullptr);
		std::string text(static_cast<size_t>(bytes), '\0');
		WideCharToMultiByte(CP_UTF8, 0, chars, length, text.data(), bytes, nullptr, nullptr);
		return text;
	}

	bool GetActive(void* object)
	{
		if (!object || !g_api.getActive) return false;
		bool active=false;
        return Value(object,g_api.getActive,active) && active;
    }
    std::string GetParentName(void* go)
    {
        auto t=Invoke(go,g_getTransform,nullptr);
        auto parent=t ? Invoke(t,g_parent,nullptr):nullptr;
        return parent ? GetName(parent):std::string{};
    }
    int GetDepth(void* tr)
    {
        int d=0;
        while(tr && d<32 && (tr=Invoke(tr,g_parent,nullptr))) ++d;
        return d;
    }
    int GetId(void* obj)
    {
        int id=0;
        return obj && Value(obj,g_api.instanceId,id) ? id:0;
    }
    // -------------------------------------------------------------- classify
	std::string PropLabel(const std::string& prop)
	{
		if (prop == "binder") return "文件夹";
		if (prop == "boardpen") return "白板笔";
		if (prop == "dresscurtain") return "更衣帘";
		if (prop == "microphone") return "麦克风";
		if (prop == "microphonerecord") return "录音麦";
		if (prop == "mirror") return "镜子";
		if (prop == "indicatorstick") return "指示棒";
		if (prop == "smartphone") return "手机";
		return prop;
	}

	std::string StripDigits(const std::string& token)
	{
		size_t end = token.size();
		while (end > 0 && token[end - 1] >= '0' && token[end - 1] <= '9') --end;
		return token.substr(0, end);
	}

	std::string MapLookup(const std::string& token, const std::pair<const char*, const char*>* table, size_t count)
	{
		const std::string key = StripDigits(token);
		for (size_t i = 0; i < count; ++i)
			if (key == table[i].first) return table[i].second;
		for (size_t i = 0; i < count; ++i)
			if (key.rfind(table[i].first, 0) == 0) return table[i].second;
		return "";
	}

	std::string TranslateToken(const std::string& token)
	{
		static const std::pair<const char*, const char*> table[] = {
			{"drum", "鼓"}, {"cube", "方块"}, {"tinplate", "铁板"}, {"fence", "围栏"},
			{"curtain", "帘"}, {"door", "门"}, {"window", "窗"}, {"table", "桌"},
			{"chair", "椅"}, {"sofa", "沙发"}, {"shelf", "架"}, {"plant", "植物"},
			{"screen", "屏"}, {"floor", "地板"}, {"wall", "墙"}, {"ceiling", "天花板"},
			{"stage", "舞台"}, {"pole", "杆"}, {"box", "箱"}, {"barrel", "桶"},
			{"tire", "轮胎"}, {"cone", "锥"}, {"sign", "牌"}, {"light", "灯"},
			{"raillight", "轨道灯"}, {"camera", "相机"}, {"truss", "桁架"},
			{"cushion", "坐垫"}, {"book", "书"}, {"poster", "海报"}, {"towel", "毛巾"},
			{"basket", "篮"}, {"bag", "包"}, {"clock", "钟"}, {"mirror", "镜子"},
			{"normal", "普通"}, {"common", "通用"}, {"variant", "变体"},
			{"fin", "决赛"}, {"mid", "中间"}, {"nia", "N.I.A"}, {"hif", "H.I.F"},
			{"body", "身体"}, {"face", "脸"}, {"hair", "头发"},
			{"weed", "杂草"}, {"sweets", "甜点"}, {"file", "文件"}, {"snow", "雪"},
			{"musicstand", "谱架"}, {"tape", "胶带"}, {"seal", "封条"},
			{"brock", "砖"}, {"brick", "砖"}, {"toro", "灯笼"}, {"tent", "帐篷"},
			{"meal", "餐食"}, {"bodyc", "身体部件"}, {"l1", "灯"}
		};
		return MapLookup(token, table, sizeof(table) / sizeof(table[0]));
	}

	std::string TranslateCategory(const std::string& token)
	{
		static const std::pair<const char*, const char*> table[] = {
			{"furniture", "家具"}, {"plant", "植物"}, {"poster", "海报"}, {"book", "书"},
			{"electronics", "电器"}, {"homeobjects", "家居物件"}, {"stationary", "文具"},
			{"office", "办公用品"}, {"cosmetics", "化妆品"}, {"nature", "自然物"},
			{"roomaccessories", "房间装饰"}, {"sports", "运动器材"}, {"tool", "工具"},
			{"kitchenappliances", "厨房电器"}, {"food", "食物"}, {"tableware", "餐具"},
			{"container", "容器"}, {"sweets", "甜点"}, {"costume", "服装"},
			{"school", "学校用品"}, {"cardboard", "纸箱"}, {"rock", "岩石"},
			{"weed", "杂草"}, {"wood", "木材"}, {"cloth", "布料"}, {"share", "共享物件"},
			{"live", "演出"}, {"equipment", "设备"}, {"stg", "舞台"}, {"parts", "部件"},
			{"camera", "相机"}, {"lightwash", "洗墙灯"}, {"light", "灯光"}, {"truss", "桁架"}
		};
		return MapLookup(token, table, sizeof(table) / sizeof(table[0]));
	}

	std::string TranslatePlace(const std::string& token)
	{
		static const std::pair<const char*, const char*> table[] = {
			{"photobooth", "拍照棚"}, {"changingroom", "更衣室"}, {"office", "办公室"},
			{"classroom", "教室"}, {"corridor", "走廊"}, {"hall", "大厅"},
			{"studio", "摄影棚"}, {"dressroom", "更衣室"}, {"dormitory", "宿舍"},
			{"visuallessonroom", "视觉教室"}, {"city", "城市"}, {"garden", "花园"},
			{"road", "道路"}, {"live", "演出"}, {"stage", "舞台"}, {"school", "学校"},
			{"station", "车站"}, {"room", "房间"}, {"kitchen", "厨房"},
			{"equipment", "设备"}, {"camera", "相机"}, {"lightwash", "洗墙灯"},
			{"truss", "桁架"}, {"parts", "部件"}, {"stg", "舞台"}
		};
		return MapLookup(token, table, sizeof(table) / sizeof(table[0]));
	}

	std::string VariantTag(const std::string& name)
	{
		const size_t pos = name.find(" Variant");
		if (pos == std::string::npos) return "";
		std::string digits;
		for (size_t i = pos + 8; i < name.size(); ++i)
			if (name[i] >= '0' && name[i] <= '9') digits += name[i];
		return digits.empty() ? " #?" : (" #" + digits);
	}

	std::string NodeLabel(const std::string& node)
	{
		if (node.empty()) return "";
		size_t split = node.size();
		while (split > 0 && node[split - 1] >= '0' && node[split - 1] <= '9') --split;
		const std::string base = node.substr(0, split);
		const std::string number = node.substr(split);
		std::string translated = TranslateToken(base);
		if (translated.empty()) return node;
		return translated + number;
	}

	std::string ModelLabelBase(const std::string& name)
	{
		if (name.rfind("mdl_prp_", 0) == 0)
		{
			const std::string rest = name.substr(8);
			const size_t us = rest.find('_');
			const std::string main = us == std::string::npos ? rest : rest.substr(0, us);
			const std::vector<std::string> parts = [&] {
				std::vector<std::string> out;
				size_t pos = 0;
				while (true)
				{
					const size_t dash = main.find('-', pos);
					out.push_back(main.substr(pos, dash == std::string::npos ? std::string::npos : dash - pos));
					if (dash == std::string::npos) break;
					pos = dash + 1;
				}
				return out;
			}();
			std::string label = PropLabel(parts[0]);
			if (parts.size() > 1 && !parts[1].empty()) label += " " + parts[1];
			if (parts.size() > 2) label += " #" + parts[2];
			return label;
		}
		if (name.rfind("mdl_env_cmn-parts_", 0) == 0)
		{
			const std::string rest = name.substr(18);
			const size_t us = rest.find('_');
			const std::string main = us == std::string::npos ? rest : rest.substr(0, us);
			const std::string node = us == std::string::npos ? "" : rest.substr(us + 1);
			std::vector<std::string> parts;
			size_t pos = 0;
			while (true)
			{
				const size_t dash = main.find('-', pos);
				parts.push_back(main.substr(pos, dash == std::string::npos ? std::string::npos : dash - pos));
				if (dash == std::string::npos) break;
				pos = dash + 1;
			}
			const std::string category = parts.empty() ? "" : parts[0];
			const std::string place = parts.size() > 1 ? parts[1] : "";
			const std::string index = parts.size() > 2 ? parts[2] : "";
			std::string label = TranslateCategory(category);
			if (label.empty()) label = category;
			const std::string placeLabel = TranslatePlace(place);
			const std::string placeText = placeLabel.empty() ? place : placeLabel;
			if (!placeText.empty() && placeText != label) label += "·" + placeText;
			if (!index.empty()) label += " #" + index;
			const std::string nodeLabel = NodeLabel(node);
			if (!nodeLabel.empty()) label += "·" + nodeLabel;
			return label;
		}
		if (name.rfind("mdl_env_grp_", 0) == 0)
		{
			const std::string rest = name.substr(12);
			const std::string stage = rest.substr(0, rest.find('-'));
			std::string label;
			if (stage == "audition") label = "试镜舞台";
			else if (stage == "produce") label = "培育演出";
			else if (stage == "cache") label = "场景缓存组";
			else label = "场景组";
			std::vector<std::string> parts;
			size_t pos = 0;
			while (true)
			{
				const size_t dash = rest.find('-', pos);
				parts.push_back(rest.substr(pos, dash == std::string::npos ? std::string::npos : dash - pos));
				if (dash == std::string::npos) break;
				pos = dash + 1;
			}
			if (parts.size() > 1) label += " #" + parts[1];
			if (parts.size() > 2 && !parts[2].empty())
			{
				const std::string v = TranslateToken(parts[2]);
				label += "·" + (v.empty() ? parts[2] : v);
			}
			return label;
		}
		if (name.rfind("mdl_chr_", 0) == 0)
		{
			const std::string rest = name.substr(8);
			const std::string part = rest.substr(rest.rfind('_') + 1);
			const std::string body = rest.substr(0, rest.rfind('_'));
			std::string label = "人物";
			if (!body.empty()) label += "·" + body;
			if (part == "body") label += "·身体";
			else if (part == "face") label += "·脸";
			else if (part == "hair") label += "·头发";
			else if (!part.empty()) label += "·" + part;
			return label;
		}
		if (name.rfind("fbx_", 0) == 0)
		{
			const std::string inner = name.substr(4);
			if (inner.rfind("mdl_env_", 0) == 0)
			{
				const std::string label = ModelLabelBase(inner);
				if (!label.empty()) return label;
			}
			return "场景预制体";
		}
		return "";
	}

	std::string ModelLabel(const std::string& name)
	{
		const std::string tag = VariantTag(name);
		std::string clean = name;
		const size_t variantPos = clean.find(" Variant");
		if (variantPos != std::string::npos) clean.resize(variantPos);
		return ModelLabelBase(clean) + tag;
	}

	std::string CategoryOf(const std::string& name)
	{
		if (name.rfind("mdl_env_cmn-parts_", 0) == 0)
		{
			const std::string rest = name.substr(18);
			std::string kind = rest.substr(0, rest.find('-'));
			if (kind == "furniture") kind = "家具";
			if (kind == "fence") kind = "围栏";
			return "场景公共部件/" + kind;
		}
		if (name.rfind("mdl_env_grp_", 0) == 0)
		{
			const std::string rest = name.substr(12);
			if (rest.rfind("audition", 0) == 0) return "场景组/试镜舞台";
			if (rest.rfind("produce", 0) == 0) return "场景组/培育演出";
			if (rest.rfind("cache", 0) == 0) return "场景组/缓存";
			return "场景组/其他";
		}
		if (name.rfind("mdl_prp_", 0) == 0)
		{
			const std::string rest = name.substr(8);
			return "道具/" + PropLabel(rest.substr(0, rest.find('-')));
		}
		if (name.rfind("mdl_chr_", 0) == 0) return "人物";
		std::string lower = name;
		for (char& c : lower) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
		if (lower.find("light") != std::string::npos || lower.find("spot") != std::string::npos ||
			lower.find("rim") != std::string::npos || lower.find("ambient") != std::string::npos)
			return "光影";
		return "未分类";
	}

	struct Annotation { const char* category; const char* label; };

	Annotation LookupAnnotation(const std::string& name)
	{
		auto has = [&](const char* token) { return name.find(token) != std::string::npos; };
		if (has("ps_") || has("particle") || has("smoke") || has("fireball") || has("spark") || has("trail") || has("beam"))
			return {"特效", "粒子/特效"};
		if (has("flare") || has("glow") || has("lens") || has("spectrum"))
			return {"特效", "光晕/镜头效果"};
		if (has("baton") || has("penlight") || has("cheer"))
			return {"演出道具", "荧光棒/应援棒"};
		if (has("fence") || has("Geo_") || has("floor") || has("wall") || has("chair") || has("desk") || has("stage"))
			return {"场景几何", "场景几何体"};
		if (has("Hand") || has("Thumb") || has("Shoulder") || has("Arm") || has("Leg") || has("Foot") ||
			has("Head") || has("Neck") || has("Spine") || has("Chest") || has("Hip") || has("Toe") ||
			has("Index") || has("Middle") || has("Ring") || has("Pinky") || has("Jaw") || has("Eye") ||
			has("Brow") || has("Lip") || has("Root") || has("body") || has("Armature"))
			return {"骨骼", "骨骼/角色部件"};
		if (has("Light") || has("light") || has("Spot") || has("spot"))
			return {"灯光", "灯光"};
		if (has("Camera") || has("camera"))
			return {"相机", "相机"};
		if (has("Canvas") || has("Text") || has("Button") || has("Panel") || has("Image"))
			return {"UI", "界面元素"};
		return {"未识别", ""};
	}

	bool IsProtectedName(const std::string& name)
	{
		if (name.rfind("mdl_chr_", 0) == 0) return true;
		if (name.rfind("mdl_env_grp_", 0) == 0) return true;
		std::string lower = name;
		for (char& c : lower) c = static_cast<char>(tolower(static_cast<unsigned char>(c)));
		static const char* tokens[] = {"actor", "idol", "camera", "light", "stage", "spot", "rim"};
		for (const char* token : tokens)
			if (lower.find(token) != std::string::npos) return true;
		return false;
	}

	// ---------------------------------------------------------------- state
	struct Item
	{
		int id = 0;
		std::string name;
		std::string category;
		std::string note;
		std::string parent;
		bool active = true;
		bool protectedNode = false;
	};

	std::mutex g_mutex;
	std::vector<Item> g_items;
	std::vector<std::pair<int, Root>> g_objects;
    std::unordered_map<int,size_t> g_sceneIndex;
    struct SceneChange {uintptr_t identity;bool active,overrideProtection;};
    using SceneBatch=std::unordered_map<int,SceneChange>;
    SceneBatch g_sceneRequests;
	std::atomic<bool> g_forceScan{false};
	std::atomic<bool> g_ignoreProtection{false};
    // Called with g_mutex held. Never resolve managed objects from a UI thread.
    void RequestScene(int id,bool active){
        auto it=g_sceneIndex.find(id);
        if(it==g_sceneIndex.end())return;
        auto i=it->second;
        g_sceneRequests[id]={g_objects[i].second.identity,active,g_ignoreProtection.load()};
    }
    // Only Tick replaces the snapshot. Keep Unity calls outside g_mutex.
    void ApplyScene(const SceneBatch& batch){
        bool changed=false;
        for(auto& [id,request]:batch){
            auto it=g_sceneIndex.find(id);
            if(it==g_sceneIndex.end())continue;
            auto i=it->second;
            const auto& root=g_objects[i].second;
            if(root.identity!=request.identity)continue;
            if(!request.active&&g_items[i].protectedNode&&
               !(request.overrideProtection&&g_ignoreProtection.load()))continue;
            auto obj=root.get();
            if(!obj||GetId(obj)!=id)continue;
            bool active=request.active,success=false;
            void* args[]={&active};
            Invoke(obj,g_api.setActive,args,&success);
            changed=true;
            bool actual=false;
            if(!success||root.get()!=obj||!Value(obj,g_api.getActive,actual)){
                Log("[SRM] scene write or readback failed id=%d",id);
                continue;
            }
            std::lock_guard lock(g_mutex);
            g_items[i].active=actual;
        }
        // Parent activation also changes effective visibility of its children.
        if(changed)g_forceScan.store(true);
    }
	std::atomic<bool> g_showAll{false};
	std::atomic<bool> g_chineseFirst{true};
	std::atomic<ULONGLONG> g_lastPaint{0};
	bool g_restoreAll = false;
	const GakuDesktopUiService* g_uiService = nullptr;
	std::chrono::steady_clock::time_point g_lastScan{};


	// ------------------------------------------------------------ web panel
	std::wstring g_webAssetsDir;
	const wchar_t* g_webEntry = L"index.html";
	const wchar_t* g_webHost = L"gakusmm.local";
	GakuWebPanelEventSink g_webSink = nullptr;
	void* g_webSinkUser = nullptr;
	std::atomic<bool> g_webPanelVisible{false};
	GakuWebPanelServiceV1 g_motionPanel{};
	bool g_motionPanelReady = false;
	const GakuHostApi* g_host = nullptr;

#include "InstancePicker.inl"

	std::string JsonEscape(const std::string& value)
	{
		std::string out;
		out.reserve(value.size() + 8);
		for (char c : value)
		{
			switch (c)
			{
			case '"': out += "\\\""; break;
			case '\\': out += "\\\\"; break;
			case '\n': out += "\\n"; break;
			case '\r': out += "\\r"; break;
			case '\t': out += "\\t"; break;
			default:
				if (static_cast<unsigned char>(c) < 0x20) out += '?';
				else out += c;
			}
		}
		return out;
	}

	long long JsonInt(const std::string& json, const char* key, long long fallback = 0)
	{
		const std::string needle = std::string("\"") + key + "\":";
		const size_t pos = json.find(needle);
		if (pos == std::string::npos) return fallback;
		return strtoll(json.c_str() + pos + needle.size(), nullptr, 10);
	}

	std::string JsonString(const std::string& json, const char* key)
	{
		const std::string needle = std::string("\"") + key + "\":\"";
		const size_t pos = json.find(needle);
		if (pos == std::string::npos) return {};
		size_t start = pos + needle.size();
		size_t end = start;
		while (end < json.size() && json[end] != '"') ++end;
		return json.substr(start, end - start);
	}

    std::vector<int> JsonIds(const std::string& json)
    {
        const auto key=json.find("\"ids\"");
        if(key==std::string::npos)return {};
        auto p=json.data()+key+5,end=json.data()+json.size();
        auto space=[&]{while(p<end&&(*p==' '||*p=='\n'||*p=='\t'||*p=='\r'))++p;};
        space();if(p==end||*p++!=':')return {};
        space();if(p==end||*p++!='[')return {};
        std::vector<int> ids;
        for(;;){
            space();
            int id=0;
            auto value=std::from_chars(p,end,id);
            if(value.ec!=std::errc{}||!id||(*p=='0')||(*p=='-'&&p[1]=='0'))return {};
            ids.push_back(id);
            p=value.ptr;space();
            if(p==end)return {};
            if(*p==']')return ids;
            if(*p++!=',')return {};
        }
    }

	bool JsonBool(const std::string& json, const char* key, bool fallback = false)
	{
		const std::string needle = std::string("\"") + key + "\":";
		const size_t pos = json.find(needle);
		if (pos == std::string::npos) return fallback;
		const size_t value = pos + needle.size();
		if (json.compare(value, 4, "true") == 0) return true;
		if (json.compare(value, 5, "false") == 0) return false;
		return fallback;
	}

	GakuStatus WebGetAssets(void*, GakuWebPanelAssetsV1* output)
	{
		if (!output) return GAKU_E_INVALID_ARGUMENT;
		output->abiVersion = GAKU_WEB_PANEL_VERSION;
		output->structSize = sizeof(GakuWebPanelAssetsV1);
		output->assetsDir = g_webAssetsDir.c_str();
		output->entryPath = g_webEntry;
		output->virtualHost = g_webHost;
		return GAKU_OK;
	}

	void WebOnShow(void*)
	{
		g_webPanelVisible.store(true, std::memory_order_relaxed);
		g_forceScan.store(true, std::memory_order_relaxed);
	}

	void WebOnHide(void*)
	{
		g_webPanelVisible.store(false, std::memory_order_relaxed);
	}
	void WebOnTick(void*) {}
	void WebOnShutdown(void*) {}

	void WebSetSink(void*, GakuWebPanelEventSink sink, void* userData)
	{
		g_webSink = sink;
		g_webSinkUser = userData;
	}

	double JsonDouble(const std::string& json, const char* key, double fallback = 0.0)
	{
		const std::string needle = std::string("\"") + key + "\":";
		const size_t pos = json.find(needle);
		if (pos == std::string::npos) return fallback;
		return strtod(json.c_str() + pos + needle.size(), nullptr);
	}

	bool QueryMotionState(std::string& payload)
	{
		if (!g_motionPanelReady && g_host && g_host->queryService)
		{
			GakuWebPanelServiceV1 panel{};
			const GakuStatus queryStatus = g_host->queryService(g_host->hostContext, "gakumotion.web-panel/v1",
				GAKU_WEB_PANEL_VERSION, sizeof(panel), &panel);
			if (queryStatus == GAKU_OK && panel.handleMessage)
			{
				g_motionPanel = panel;
				g_motionPanelReady = true;
				Log("[SRM] motion panel connected (lazy)");
			}
			else
			{
				static bool logged = false;
				if (!logged) { logged = true; Log("[SRM] motion panel query status=%d", static_cast<int>(queryStatus)); }
			}
		}
		if (!g_motionPanelReady || !g_motionPanel.handleMessage)
		{
			payload = "{\"available\":false}";
			return false;
		}
		static std::atomic<int> requestId{1};
		const std::string request = "{\"v\":1,\"type\":\"request\",\"id\":" +
			std::to_string(requestId.fetch_add(1)) + ",\"method\":\"state.get\",\"params\":{}}";
		uint32_t required = 0;
		GakuStatus status = g_motionPanel.handleMessage(g_motionPanel.context, request.c_str(), 0, nullptr, &required);
		if (status == GAKU_E_SIZE && required > 0)
		{
			std::vector<char> buffer(static_cast<size_t>(required) + 1, 0);
			status = g_motionPanel.handleMessage(g_motionPanel.context, request.c_str(),
				static_cast<uint32_t>(buffer.size()), buffer.data(), &required);
			if (status == GAKU_OK)
			{
				const std::string full(buffer.data());
				const size_t playerPos = full.find("\"player\":");
				const std::string json = playerPos == std::string::npos ? full : full.substr(playerPos);
				const std::string state = JsonString(json, "state");
				const double time = JsonDouble(json, "time");
				const double duration = JsonDouble(json, "duration");
				const double speed = JsonDouble(json, "speed", 1.0);
				const bool playing = state == "playing";
				payload = "{\"available\":true,\"playing\":";
				payload += playing ? "true" : "false";
				payload += ",\"state\":\"" + JsonEscape(state) + "\"";
				payload += ",\"time\":" + std::to_string(time);
				payload += ",\"duration\":" + std::to_string(duration);
				payload += ",\"speed\":" + std::to_string(speed);
				payload += '}';
				return true;
			}
		}
		if (status != GAKU_OK)
		{
			static bool logged = false;
			if (!logged) { logged = true; Log("[SRM] motion state query failed status=%d required=%u", static_cast<int>(status), required); }
			payload = "{\"available\":false}";
			return false;
		}
		const std::string json = request;
		const std::string state = JsonString(json, "state");
		const double time = JsonDouble(json, "time");
		const double duration = JsonDouble(json, "duration");
		const double speed = JsonDouble(json, "speed", 1.0);
		const bool playing = state == "playing";
		payload = "{\"available\":true,\"playing\":";
		payload += playing ? "true" : "false";
		payload += ",\"state\":\"" + JsonEscape(state) + "\"";
		payload += ",\"time\":" + std::to_string(time);
		payload += ",\"duration\":" + std::to_string(duration);
		payload += ",\"speed\":" + std::to_string(speed);
		payload += '}';
		return true;
	}

#include "Updates.inl"
	GakuStatus WebHandleMessage(void*, const char* requestJson, uint32_t responseCapacity,
		char* responseJson, uint32_t* requiredBytes)
	{
		if (!requestJson) return GAKU_E_INVALID_ARGUMENT;
		const std::string request = requestJson;
		const long long requestId = JsonInt(request, "id", 0);
		const std::string method = JsonString(request, "method");
		std::string payload = "{}";
		bool ok = true;
		std::string message;

		if (method == "picker.state") {
            payload=Picker::State(JsonInt(request,"revision"),Picker::ModelMonitor::window.load()!=nullptr,
                Picker::PickerKeys::Warnings());
        }
        else if(method=="release.check"||method=="release.open"){
            if(responseJson&&responseCapacity>=128){
                bool success=method=="release.check"?Updates::Start(JsonInt(request,"token"),JsonInt(request,"preview")==1):
                    Updates::Open(JsonString(request,"tag"));
                payload=success?R"({"accepted":true})":R"({"accepted":false})";
            }
        }
        else if(method=="release.read")payload=Updates::Read(JsonInt(request,"token"),JsonInt(request,"offset"));
        else if(method=="picker.image"){
            // Size probes must not append the same data twice.
            if(responseJson&&responseCapacity>=128)
                ok=Picker::Picture::Receive(int(JsonInt(request,"token")),int(JsonInt(request,"offset")),JsonString(request,"data"));
            payload=ok?"{}":R"({"message":"invalid image chunk"})";
        }
        else if (method == "picker.command") {
            // Both possible replies fit in 128 bytes. A size probe never enqueues.
            if(responseJson&&responseCapacity>=128){
                ok=Picker::Queue(JsonString(request,"action"),int(JsonInt(request,"target")));
                if(!ok)payload=R"({"code":"picker_queue_full"})";
            }
        }
        else if (method == "scene.list")
		{
			std::vector<Item> copy;
			{
				std::lock_guard<std::mutex> lock(g_mutex);
				copy = g_items;
			}
			std::string items = "[";
			for (size_t i = 0; i < copy.size(); ++i)
			{
				const Item& item = copy[i];
				if (i) items += ',';
				items += "{\"id\":" + std::to_string(item.id);
				items += ",\"name\":\"" + JsonEscape(item.name) + "\"";
				items += ",\"category\":\"" + JsonEscape(item.category) + "\"";
				items += ",\"note\":\"" + JsonEscape(item.note) + "\"";
				items += ",\"active\":";
				items += item.active ? "true" : "false";
				items += ",\"protected\":";
				items += item.protectedNode ? "true" : "false";
				items += '}';
			}
			items += ']';
			std::lock_guard<std::mutex> guard(Picker::statusMutex);
			payload = "{\"items\":" + items + ",\"pickStatus\":\"" + JsonEscape(Picker::status) + "\"}";
		}
		else if (method == "scene.hide" || method == "scene.show")
		{
            // A response size probe must not enqueue a second copy.
            if(responseJson&&responseCapacity>=128){
                const auto ids=JsonIds(request);
                std::lock_guard lock(g_mutex);
                for(int id:ids)RequestScene(id,method=="scene.show");
            }
            payload="{\"ok\":true}";
		}
		else if (method == "scene.setShowAll")
		{
			g_showAll.store(JsonBool(request, "enabled", false), std::memory_order_relaxed);
			g_forceScan.store(true, std::memory_order_relaxed);
			payload = "{\"ok\":true}";
		}
		else if (method == "scene.setIgnoreProtection")
		{
			g_ignoreProtection.store(JsonBool(request, "enabled", false), std::memory_order_relaxed);
			payload = "{\"ok\":true}";
		}
		else if (method == "motion.state")
		{
			QueryMotionState(payload);
		}
		else if (method == "scene.refresh")
		{
			g_forceScan.store(true, std::memory_order_relaxed);
			payload = "{\"ok\":true}";
		}
		else
		{
			ok = false;
			message = "unknown method";
			payload = "{\"code\":\"unknown_method\",\"message\":\"" + JsonEscape(method) + "\"}";
		}

		std::string response = "{\"v\":1,\"type\":\"response\",\"id\":" + std::to_string(requestId) + ",\"ok\":";
		response += ok ? "true" : "false";
		response += ok ? ",\"result\":" : ",\"error\":";
		response += payload + '}';
		const bool fixedReply=method=="release.check"||method=="release.open"||method=="picker.image"||method=="picker.command"||method=="scene.show"||method=="scene.hide";
        auto bytes=static_cast<uint32_t>(response.size()+1);
        if(fixedReply&&bytes<128)bytes=128;
        if(requiredBytes)*requiredBytes=bytes;
        if(!responseJson||responseCapacity<bytes)return GAKU_E_SIZE;
        if(fixedReply)memset(responseJson,0,bytes);
        memcpy(responseJson, response.c_str(), response.size() + 1);
		return GAKU_OK;
	}


	// ------------------------------------------------------ resource service
	std::wstring g_resourceRoot;

	bool SafeRelativePath(const std::string& relative)
	{
		if (relative.empty()) return false;
		if (relative[0] == '/' || relative[0] == '\\' || relative[0] == ':') return false;
		if (relative.find(':') != std::string::npos) return false;
		size_t start = 0;
		while (start <= relative.size())
		{
			const size_t slash = relative.find_first_of("/\\", start);
			const std::string part = relative.substr(start, slash == std::string::npos ? std::string::npos : slash - start);
			if (part == "..") return false;
			if (slash == std::string::npos) break;
			start = slash + 1;
		}
		return true;
	}

	GakuStatus ResourceGetRootDir(void*, uint32_t capacityChars, wchar_t* path, uint32_t* requiredChars)
	{
		const uint32_t required = static_cast<uint32_t>(g_resourceRoot.size() + 1);
		if (requiredChars) *requiredChars = required;
		if (!path || capacityChars < required) return GAKU_E_SIZE;
		memcpy(path, g_resourceRoot.c_str(), required * sizeof(wchar_t));
		return GAKU_OK;
	}

	GakuStatus ResourceReadFile(void*, const char* relativePathUtf8, uint32_t capacityBytes,
		uint8_t* data, uint32_t* requiredBytes)
	{
		if (!relativePathUtf8 || !SafeRelativePath(relativePathUtf8)) return GAKU_E_INVALID_ARGUMENT;
		wchar_t relativeWide[1024]{};
		const int wideLength = MultiByteToWideChar(CP_UTF8, 0, relativePathUtf8, -1, relativeWide, 1024);
		if (wideLength <= 0) return GAKU_E_INVALID_ARGUMENT;
		for (wchar_t& ch : relativeWide)
			if (ch == L'/') ch = L'\\';
		const std::wstring full = g_resourceRoot + L"\\" + relativeWide;
		FILE* file = _wfopen(full.c_str(), L"rb");
		if (!file) return GAKU_E_UNAVAILABLE;
		fseek(file, 0, SEEK_END);
		const long size = ftell(file);
		fseek(file, 0, SEEK_SET);
		if (size < 0) { fclose(file); return GAKU_E_UNAVAILABLE; }
		const uint32_t required = static_cast<uint32_t>(size);
		if (requiredBytes) *requiredBytes = required;
		if (!data || capacityBytes < required) { fclose(file); return GAKU_E_SIZE; }
		const size_t read = fread(data, 1, required, file);
		fclose(file);
		return read == required ? GAKU_OK : GAKU_E_UNAVAILABLE;
	}


	// --------------------------------------------------------- asset service
	void* LoadBundleCached(const std::string& path)
	{
		{
			std::lock_guard<std::mutex> lock(g_assetMutex);
			const auto found = g_assetBundles.find(path);
			if (found != g_assetBundles.end()) {
                if(auto obj=found->second.get()) return obj;
                if(!findById) return nullptr;
                g_assetBundles.erase(found);
            }
		}
		if (!g_api.stringNew) return nullptr;
		void* bundle = nullptr;
		try
		{
			if (g_loadFromFile)
			{
				void* managedPath = g_api.stringNew(path.c_str());
				if (!managedPath) return nullptr;
				// 统一走 il2cpp_runtime_invoke，避免手写原生签名的 ABI 差异
				if (g_loadFromFileArgc3)
				{
					uint32_t crc = 0;
					uint64_t offset = 0;
					void* args[]{ managedPath, &crc, &offset };
					bundle = Invoke(nullptr, g_loadFromFile, args);
				}
				else
				{
					void* args[]{ managedPath };
					bundle = Invoke(nullptr, g_loadFromFile, args);
				}
			}
			else if (g_loadFromMemory && g_api.arrayNew && g_byteClass)
			{
				// LoadFromFile is stripped in this build: read the bundle and call
				// LoadFromMemory(byte[], uint crc). CRC 0 disables the check.
				wchar_t widePath[MAX_PATH * 4]{};
				if (MultiByteToWideChar(CP_UTF8, 0, path.c_str(), -1, widePath, MAX_PATH * 4) > 0)
				{
					FILE* file = _wfopen(widePath, L"rb");
					if (file)
					{
						fseek(file, 0, SEEK_END);
						const long size = ftell(file);
						fseek(file, 0, SEEK_SET);
						if (size > 0 && size < (1 << 30))
						{
							std::vector<uint8_t> bytes(static_cast<size_t>(size));
							const size_t read = fread(bytes.data(), 1, bytes.size(), file);
							fclose(file);
							file = nullptr;
							if (read == bytes.size())
							{
								Log("[SRM] load: bytes=%zu arrayNew...", bytes.size());
								void* array = g_api.arrayNew(g_byteClass, bytes.size());
								Log("[SRM] load: array=%p", array);
								if (array)
								{
									memcpy(static_cast<char*>(array) + 0x20, bytes.data(), bytes.size());
									Log("[SRM] load: calling LoadFromMemory argc2=%d", g_loadFromMemoryArgc2 ? 1 : 0);
									if (g_loadFromMemoryArgc2)
									{
										uint32_t crc = 0;
										void* args[]{ array, &crc };
										bundle = Invoke(nullptr, g_loadFromMemory, args);
									}
									else
									{
										void* args[]{ array };
										bundle = Invoke(nullptr, g_loadFromMemory, args);
									}
									Log("[SRM] load: LoadFromMemory returned %p", bundle);
								}
							}
						}
						if (file) fclose(file);
					}
				}
			}
		}
		catch (...)
		{
			return nullptr;
		}
		if (!bundle)
		{
			static std::set<std::string> logged;
			if (logged.insert(path).second) Log("[SRM] load bundle failed: %s", path.c_str());
			return nullptr;
		}
		{
			std::lock_guard<std::mutex> lock(g_assetMutex);
			g_assetBundles.try_emplace(path,bundle);
		}
		Log("[SRM] bundle loaded: %s", path.c_str());
		return bundle;
	}

	void* LoadShaderFromBundle(const char* bundlePathUtf8, const char* assetNameUtf8)
	{
		if (GetCurrentThreadId()!=unityThread || !bundlePathUtf8 || !*bundlePathUtf8) return nullptr;
		if (!g_api.ready || !g_shaderType) return nullptr;
		Log("[SRM] shader request begin");
        void* bundle = LoadBundleCached(bundlePathUtf8);
		Log("[SRM] shader: bundle=%p", bundle);
		if (!bundle) return nullptr;
		try
		{
			if (assetNameUtf8 && *assetNameUtf8)
			{
				if (!g_loadAsset || !g_api.stringNew) return nullptr;
				void* managedName = g_api.stringNew(assetNameUtf8);
				if (!managedName) return nullptr;
				void* args[]{ managedName, g_shaderType };
				Log("[SRM] shader: LoadAsset('%s') ...", assetNameUtf8);
				void* asset = Invoke(bundle, g_loadAsset, args);
				Log("[SRM] shader: LoadAsset returned %p", asset);
				return asset;
			}
			if (!g_loadAllAssets) return nullptr;
			void* args[]{ g_shaderType };
			void* array = Invoke(bundle, g_loadAllAssets, args);
			if (!array || !g_api.arrayLength || g_api.arrayLength(array) == 0) return nullptr;
			return *reinterpret_cast<void**>(static_cast<char*>(array) + 0x20);
		}
		catch (...)
		{
			Log("[SRM] load shader failed");
			return nullptr;
		}
	}

	void ReleaseBundle(const char* bundlePathUtf8)
	{
		if (GetCurrentThreadId()!=unityThread || !bundlePathUtf8) return;
		void* bundle = nullptr;
		{
			std::lock_guard<std::mutex> lock(g_assetMutex);
			const auto found = g_assetBundles.find(bundlePathUtf8);
			if (found == g_assetBundles.end()) return;
			bundle = found->second.get();
			g_assetBundles.erase(found);
		}
		if (bundle && g_unloadBundle)
		{
			try
			{
				bool unloadAll = false;
				void* args[]{ &unloadAll };
				Invoke(bundle, g_unloadBundle, args);
			}
			catch (...) {}
		}
	}

	// -------------------------------------------------------------- callbacks
	GakuStatus Activate(const GakuHostApi* host, void** pluginState)
	{
		if (pluginState) *pluginState = nullptr;
		if(!host || host->abiVersion!=GAKU_ABI_VERSION || host->structSize<sizeof(GakuHostApi)) return GAKU_E_VERSION;
        static GakuHostApi hostCopy{};
        hostCopy=*host;
        g_host=&hostCopy;
        Picker::PickerKeys::Start();
		{
			wchar_t modulePath[MAX_PATH]{};
			HMODULE self = nullptr;
			GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
				reinterpret_cast<LPCWSTR>(&Activate), &self);
			GetModuleFileNameW(self, modulePath, MAX_PATH);
			std::wstring dir(modulePath);
			const size_t slash = dir.find_last_of(L"\\/");
			if (slash != std::wstring::npos) dir.resize(slash + 1);
			g_webAssetsDir = dir + L"GakuSRM.UI";
			g_resourceRoot = g_webAssetsDir;
		}
		if (host && host->queryService)
		{
			GakuWebPanelServiceV1 panel{};
			if (host->queryService(host->hostContext, "gakumotion.web-panel/v1",
				GAKU_WEB_PANEL_VERSION, sizeof(panel), &panel) == GAKU_OK && panel.handleMessage)
			{
				g_motionPanel = panel;
				g_motionPanelReady = true;
			}
		}
		if (host && host->registerService)
		{
			static GakuWebPanelServiceV1 webPanel{GAKU_WEB_PANEL_VERSION, sizeof(GakuWebPanelServiceV1), nullptr,
				WebGetAssets, WebOnShow, WebOnHide, WebOnTick, WebSetSink, WebHandleMessage, WebOnShutdown};
			host->registerService(host->hostContext, "gakusrm.web-panel/v1", sizeof(webPanel), &webPanel);
			static GakuSrmResourceServiceV1 resource{GAKU_SRM_RESOURCE_ABI_VERSION, sizeof(GakuSrmResourceServiceV1), nullptr,
				ResourceGetRootDir, ResourceReadFile};
			host->registerService(host->hostContext, GAKU_SRM_RESOURCE_SERVICE, sizeof(resource), &resource);
			static GakuSrmAssetApiV1 assets{GAKU_SRM_ASSET_API_VERSION, sizeof(GakuSrmAssetApiV1),
				LoadShaderFromBundle, ReleaseBundle};
			host->registerService(host->hostContext, GAKU_SRM_ASSET_SERVICE, sizeof(assets), &assets);
		}
		if (host && host->queryService)
		{
			static GakuDesktopUiService service{};
			if (host->queryService(host->hostContext, GAKU_SERVICE_DESKTOP_UI,
				GAKU_ABI_VERSION, sizeof(service), &service) == GAKU_OK)
				g_uiService = &service;
		}
		return GAKU_OK;
	}

	void RuntimeReady(void*)
	{
		Log("[SRM] runtime ready");

	}

	void Tick(void*, float)
	{
		unityThread=GetCurrentThreadId();
        static const bool loaded=(LoadNameMap(),true);
        (void)loaded;
        static ULONGLONG retry{};
        if(!g_api.ready && (GetTickCount64()<retry || !InitializeApi())) {
            if(GetTickCount64()>=retry){ retry=GetTickCount64()+3000; Log("[SRM] waiting for required IL2CPP exports or metadata"); }
            return;
        }
		static const auto started = std::chrono::steady_clock::now();
		const auto now = std::chrono::steady_clock::now();
		if (now - started < std::chrono::seconds(5)) return;
        FrameObjects frame;
        static bool entered=false,passed=false;
        if(!std::exchange(entered,true)) Log("[SRM] 5s gate passed");

		const ULONGLONG paint = g_lastPaint.load(std::memory_order_relaxed);
		const bool panelVisible = (paint != 0 && (GetTickCount64() - paint) < 800) ||
			g_webPanelVisible.load(std::memory_order_relaxed);
		Picker::Run();
        bool needObjects=false;
        if(!findById) {
            std::lock_guard lock(g_mutex);
            needObjects=!g_sceneRequests.empty();
        }
        const bool scanDue = g_forceScan.exchange(false) || needObjects ||
            (panelVisible && now - g_lastScan >= std::chrono::milliseconds(1000));
		if (scanDue)
		{
			g_lastScan = now;
            static bool firstScan=true;
            if(firstScan) Log("[SRM] scene scan begin visible=%d",int(panelVisible));
            LiveScene::Scan live;
            live.Collect();
            bool inactive=true;
            void* args[]={g_api.gameObjectType,&inactive};
            void* array=Invoke(nullptr,g_api.findAll,args);
            if (!array) { std::lock_guard lock(g_mutex);g_sceneRequests.clear();Log("[SRM] FindObjectsOfType null"); return; }
			const uintptr_t count = g_api.arrayLength(array);
            if(firstScan) Log("[SRM] scene array count=%zu",size_t(count));
			void** raw = reinterpret_cast<void**>(static_cast<char*>(array) + 0x20);
			std::vector<Item> snapshot;
			std::vector<std::pair<int, Root>> objects;
			for (uintptr_t i = 0; i < count; ++i)
			{
				void* go = raw[i];
				if (!go) continue;
				const std::string name = GetName(go);
				if (name.empty() || name=="GakuSRM.CanvasOutline" || name=="GakuSRM.OutlineChild" || name=="GakuSRM.Picture" || name=="GakuSRM.WorldContour" || name.starts_with("GakuSRM.Copy_")) continue;
				const bool isModel = name.rfind("mdl_", 0) == 0;
				const bool isLight = name.find("light") != std::string::npos || name.find("Light") != std::string::npos;
				const bool inOriginalList = isModel || isLight;
				bool listed=false;
                auto mapped = LiveNames::Lookup(name,&listed);
                if (!inOriginalList && !listed && !live.owners.contains(go) &&
                    !g_showAll.load(std::memory_order_relaxed)) continue;
                auto tr = Invoke(go,g_getTransform,nullptr);
                const auto native = live.Describe(tr);
				const int id = GetId(go);
				if (!id) continue;
				Item item;
				item.id = id;
				item.name = name;
                if (const char* category=LiveScene::Category(native.role))
                {
                    item.category=category;
                    item.note=mapped && !mapped->second.empty() ? mapped->second : ModelLabel(name);
                }
                else if (inOriginalList)
				{
					item.category = CategoryOf(name);
					item.note = ModelLabel(name);
					if (mapped && !mapped->second.empty())
						item.note = mapped->second;
				}
				else if (mapped)
				{
					item.category = std::string("列表外/") + mapped->first;
					item.note = mapped->second;
				}
				else
				{
					const Annotation annotation = LookupAnnotation(name);
					item.category = std::string("列表外/") + annotation.category;
					item.note = annotation.label;
				}
				item.active = GetActive(go);
				item.parent = GetParentName(go);
				int depth = 0;
				if (g_getTransform && g_parent)
				{
					depth = GetDepth(tr);
				}
				item.protectedNode = native.protect || IsProtectedName(name) || depth <= 1 || !inOriginalList;
				snapshot.push_back(std::move(item));
				objects.emplace_back(id, Root(go,id));
			}
            std::unordered_map<int,size_t> index;
            index.reserve(snapshot.size());
            for(size_t i=0;i<snapshot.size();++i)index.emplace(snapshot[i].id,i);
            {
                std::lock_guard<std::mutex> lock(g_mutex);
                g_sceneIndex.swap(index);
                g_items.swap(snapshot);
				g_objects.swap(objects);
			}
			if (firstScan)
			{
				firstScan = false;
				size_t protectedCount = 0;
				for (const auto& item : g_items) if (item.protectedNode) ++protectedCount;
				Log("[SRM] items=%zu protected=%zu", g_items.size(), protectedCount);
			}
		}

        SceneBatch requests;
        {
            std::lock_guard lock(g_mutex);
            requests.swap(g_sceneRequests);
        }
		{
			// Right mouse sweep: select the object nearest the cursor by instance id.
			static POINT lastCursor{};
			static bool hasLast = false;
			POINT cursor{};
			GetCursorPos(&cursor);
			HWND foreground = GetForegroundWindow();
			RECT client{};
			POINT origin{};
			bool inside = false;
			if (foreground && GetClientRect(foreground, &client))
			{
				origin.x = 0; origin.y = 0;
				ClientToScreen(foreground, &origin);
				inside = cursor.x >= origin.x && cursor.x <= origin.x + client.right &&
					cursor.y >= origin.y && cursor.y <= origin.y + client.bottom;
			}
			const bool rightDown = (GetAsyncKeyState(VK_RBUTTON) & 0x8000) != 0;
			if (!Picker::ModelMonitor::Covers(cursor) && !Picker::mode && !(GetAsyncKeyState(VK_CONTROL)&0x8000) && Picker::GameWindow() && inside && rightDown && panelVisible && g_worldToScreen)
            {
                const int moved=hasLast ? abs(cursor.x-lastCursor.x)+abs(cursor.y-lastCursor.y):100;
                if(moved>2) {
                    hasLast=true;
                    lastCursor=cursor;
                    if(void* camera=Invoke(nullptr,g_cameraMain,nullptr)) {
                        double best = 1e9;
						int bestId = 0;
						for (auto& entry:g_objects) {
                            auto obj=entry.second.get();
                            if(!obj) continue;
                            auto tr=Invoke(obj,g_getTransform,nullptr);
                            Vec3 world{},screen{};
                            void* args[]={&world};
                            if(!tr || !Value(tr,g_getPosition,world) || !Value(camera,g_worldToScreen,screen,args)) continue;
                            if (screen.z <= 0.0f) continue;
							const int sx = origin.x + static_cast<int>(screen.x);
							const int sy = origin.y + static_cast<int>(client.bottom - screen.y);
							const double dx = sx - cursor.x, dy = sy - cursor.y;
							const double distance = dx * dx + dy * dy;
							if (distance < best) { best = distance; bestId = entry.first; }
						}
						if (bestId && best < 60.0 * 60.0)
						{
							std::lock_guard<std::mutex> lock(g_selectedMutex);
							g_selected.insert(bestId);
						}
					}
				}
			}
			else
			{
				hasLast = false;
			}
		}
		if(!passed && now-started>=std::chrono::seconds(15)){
            passed=true;
            Log("[SRM] tick alive 15s 0.4.1");
        }
        ApplyScene(requests);
	}

	void DesktopUi(void*)
	{
		if (!g_uiService || !g_uiService->bind) return;
		g_lastPaint.store(GetTickCount64(), std::memory_order_relaxed);
		const GakuImGuiAbi abi{IMGUI_VERSION_NUM, sizeof(ImGuiIO), sizeof(ImGuiStyle),
			sizeof(ImDrawVert), sizeof(ImDrawIdx), sizeof(ImWchar)};
		GakuDesktopUiBinding binding{};
		if (g_uiService->bind(&abi, sizeof(binding), &binding) != GAKU_OK) return;
		if (!binding.imguiContext || !binding.alloc || !binding.free) return;
		ImGui::SetAllocatorFunctions(binding.alloc, binding.free, binding.allocatorUserData);
		ImGuiContext* previous = ImGui::GetCurrentContext();
		ImGui::SetCurrentContext(static_cast<ImGuiContext*>(binding.imguiContext));

		std::vector<Item> items;
		{
			std::lock_guard<std::mutex> lock(g_mutex);
			items = g_items;
		}
		std::set<int> selected;
		{
			std::lock_guard<std::mutex> lock(g_selectedMutex);
			selected = g_selected;
		}
		static char filter[128]{};
		ImGui::TextDisabled("场景模型管理  共 %zu 个对象", items.size());
		ImGui::TextWrapped("Ctrl + 右键点选 / J 换候选 / H 显隐 / 8 恢复点选隐藏项 / 9 游戏内描边（均按住 Ctrl） / Delete 隐藏选中");
		{
			std::lock_guard<std::mutex> guard(Picker::statusMutex);
			if (!Picker::status.empty()) ImGui::TextWrapped("%s", Picker::status.c_str());
		}
		ImGui::SetNextItemWidth(220.0f);
		ImGui::InputTextWithHint("##smm_filter", "搜索名称", filter, sizeof(filter));
		if (ImGui::IsItemActive() || ImGui::GetIO().WantTextInput) Picker::textInputUntil.store(GetTickCount64()+250);
		ImGui::SameLine();
		if (ImGui::Button("刷新")) g_forceScan.store(true);
		ImGui::SameLine();
		bool ignore = g_ignoreProtection.load(std::memory_order_relaxed);
		if (ImGui::Checkbox("无视风险", &ignore)) g_ignoreProtection.store(ignore, std::memory_order_relaxed);
		if (ignore)
		{
			ImGui::SameLine();
			ImGui::TextColored(ImVec4(1.0f, 0.45f, 0.35f, 1.0f), "受保护节点可强制隐藏，可能导致游戏崩溃");
		}
		ImGui::SameLine();
		bool showAll = g_showAll.load(std::memory_order_relaxed);
		if (ImGui::Checkbox("显示全部对象", &showAll)) g_showAll.store(showAll, std::memory_order_relaxed);
		static bool onlyHidden = false;
		ImGui::SameLine();
		ImGui::Checkbox("只看已隐藏", &onlyHidden);
		ImGui::SameLine();
		bool chineseFirst = g_chineseFirst.load(std::memory_order_relaxed);
		if (ImGui::Checkbox("中文优先", &chineseFirst)) g_chineseFirst.store(chineseFirst, std::memory_order_relaxed);
		ImGui::SameLine();
		if (ImGui::Button("恢复全部"))
		{
			std::lock_guard<std::mutex> lock(g_mutex);
			for (const auto& item : g_items) RequestScene(item.id,true);
		}
		ImGui::Separator();
		std::map<std::string, std::vector<const Item*>> groups;
		const std::string needle = filter;
		for (const auto& item : items)
		{
			if (!needle.empty() && item.name.find(needle) == std::string::npos) continue;
			if (onlyHidden && item.active) continue;
			groups[onlyHidden ? "已隐藏" : item.category].push_back(&item);
		}
		int shown = 0;
		for (const auto& group : groups) shown += static_cast<int>(group.second.size());
		ImGui::TextDisabled("当前筛选 %d 个，已选 %zu 个", shown, selected.size());
		if (ImGui::Button("全选当前"))
		{
			std::lock_guard<std::mutex> lock(g_selectedMutex);
			for (const auto& group : groups)
				for (const Item* item : group.second) g_selected.insert(item->id);
		}
		ImGui::SameLine();
		if (ImGui::Button("清空选择")) { std::lock_guard<std::mutex> lock(g_selectedMutex); g_selected.clear(); }
		ImGui::SameLine();
		if (ImGui::Button("隐藏选中"))
		{
			std::lock_guard<std::mutex> lock(g_mutex);
			std::lock_guard<std::mutex> selLock(g_selectedMutex);
			for (int id : g_selected) RequestScene(id,false);
		}
		ImGui::SameLine();
		if (ImGui::Button("恢复选中"))
		{
			std::lock_guard<std::mutex> lock(g_mutex);
			std::lock_guard<std::mutex> selLock(g_selectedMutex);
			for (int id : g_selected) RequestScene(id,true);
		}
		ImGui::Separator();
		for (const auto& group : groups)
		{
			bool allSelected = !group.second.empty();
			for (const Item* item : group.second)
				if (!selected.contains(item->id)) { allSelected = false; break; }
			ImGui::PushID(group.first.c_str());
			if (ImGui::Checkbox("##group", &allSelected))
			{
				std::lock_guard<std::mutex> lock(g_selectedMutex);
				for (const Item* item : group.second)
				{
					if (allSelected) g_selected.insert(item->id);
					else g_selected.erase(item->id);
				}
			}
			ImGui::PopID();
			ImGui::SameLine();
			if (ImGui::CollapsingHeader(group.first.c_str()))
			{
				for (const Item* item : group.second)
				{
					ImGui::PushID(item->id);
					bool checked = selected.contains(item->id);
					if (ImGui::Checkbox("##sel", &checked))
					{
						std::lock_guard<std::mutex> lock(g_selectedMutex);
						if (checked) g_selected.insert(item->id);
						else g_selected.erase(item->id);
					}
					ImGui::SameLine();
					if (item->active) ImGui::TextColored(ImVec4(0.4f, 0.9f, 0.5f, 1.0f), "[显示]");
					else ImGui::TextColored(ImVec4(0.8f, 0.5f, 0.5f, 1.0f), "[隐藏]");
					ImGui::SameLine();
					if (item->protectedNode) ImGui::TextColored(ImVec4(0.9f, 0.5f, 0.3f, 1.0f), "[保护]");
					ImGui::SameLine();
					if (!item->note.empty() && g_chineseFirst)
					{
						ImGui::TextColored(ImVec4(0.65f, 0.85f, 1.0f, 1.0f), "%s", item->note.c_str());
						ImGui::SameLine();
						ImGui::TextDisabled("%s", item->name.c_str());
					}
					else
					{
						ImGui::TextUnformatted(item->name.c_str());
						if (!item->note.empty())
						{
							ImGui::SameLine();
							ImGui::TextColored(ImVec4(0.55f, 0.75f, 0.95f, 1.0f), "（%s）", item->note.c_str());
						}
					}
					if (!item->parent.empty())
					{
						ImGui::SameLine();
						ImGui::TextDisabled("上级:%s", item->parent.c_str());
					}
					ImGui::SameLine();
					const bool blockHide = item->protectedNode && !g_ignoreProtection.load(std::memory_order_relaxed);
					if (blockHide) ImGui::BeginDisabled();
					if (ImGui::SmallButton(item->protectedNode ? "强制隐藏" : "隐藏"))
					{
						std::lock_guard<std::mutex> lock(g_mutex);
						RequestScene(item->id,false);
					}
					if (blockHide) ImGui::EndDisabled();
					ImGui::SameLine();
					if (ImGui::SmallButton("恢复"))
					{
						std::lock_guard<std::mutex> lock(g_mutex);
						RequestScene(item->id,true);
					}
					ImGui::PopID();
				}
			}
		}
		ImGui::SetCurrentContext(previous);
	}

	void Shutdown(void*) { Updates::Stop(); FrameObjects frame; Picker::Stop(); {std::lock_guard lock(g_mutex);g_sceneRequests.clear();g_sceneIndex.clear();g_items.clear();g_objects.clear();} g_assetBundles.clear(); }
}

namespace
{
	const char* kMaintainers[] = {"yunjiansky-a11y"};
	const GakuPluginLocalizedTextV1 kSummaries[] = {
		{"zh-Hans", "场景资源管理：分类、搜索、隐藏/恢复、音效试听"},
		{"en", "Scene model manager: naming categories, search, hide/restore, right-drag selection"}
	};
	const GakuPluginMetadataV1 kMetadata = {
		GAKU_METADATA_ABI_VERSION, sizeof(GakuPluginMetadataV1),
		"yunjiansky-a11y", 1, 0, kMaintainers,
		"", "preview",
		"场景模型管理：命名分类、搜索、隐藏/恢复、Ctrl+右键点选、Ctrl+H 显隐、Ctrl+8 恢复",
		2, 0, kSummaries,
		"https://github.com/yunjiansky-a11y/GakuSRM",
		"https://github.com/yunjiansky-a11y/GakuSRM/releases",
		"https://github.com/yunjiansky-a11y/GakuSRM/issues",
		"MIT", "1.0.0", 0, 0, nullptr, 0, 0, nullptr
	};
}

extern "C" GAKU_PLUGIN_EXPORT GakuStatus GakuPlugin_QueryMetadata(
	uint32_t requestedAbi, uint32_t outputSize, GakuPluginMetadataV1* output)
{
	if (requestedAbi != GAKU_METADATA_ABI_VERSION) return GAKU_E_VERSION;
	if (!output) return GAKU_E_INVALID_ARGUMENT;
	if (outputSize < sizeof(GakuPluginMetadataV1)) return GAKU_E_SIZE;
	*output = kMetadata;
	return GAKU_OK;
}

extern "C" GAKU_PLUGIN_EXPORT GakuStatus GakuPlugin_Query(
	uint32_t requestedAbi, uint32_t outputSize, GakuPluginDescriptor* output)
{
	if (requestedAbi != GAKU_ABI_VERSION) return GAKU_E_VERSION;
	if (!output) return GAKU_E_INVALID_ARGUMENT;
	if (outputSize < sizeof(GakuPluginDescriptor)) return GAKU_E_SIZE;
	const GakuPluginDescriptor descriptor{GAKU_ABI_VERSION, sizeof(GakuPluginDescriptor),
		"gakusrm", "GakuSRM", "0.4.1",
		Activate, RuntimeReady, Tick, nullptr, DesktopUi, Shutdown};
	*output = descriptor;
	return GAKU_OK;
}

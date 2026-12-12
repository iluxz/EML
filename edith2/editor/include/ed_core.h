// ═══════════════════════════════════════════════════════════════
// Haydee Editor - Core Editor System
// Reconstructed from edith.exe RE
//
// Editor modes, tools, objects, history.
// Must look identical to original Edith.
// ═══════════════════════════════════════════════════════════════

#pragma once
#include "ed_ui.h"
#include "ed_viewport.h"
#include "hd_types.h"
#include <vector>
#include <string>
#include <memory>

// ═══════════════════════════════════════════════════════════════
// Editor modes
// ═══════════════════════════════════════════════════════════════

enum HDEModeType {
    HD_MODE_SELECT = 0,
    HD_MODE_TRANSLATE = 1,
    HD_MODE_ROTATE = 2,
    HD_MODE_PAINT = 3,
};

enum HDTransformSpace {
    HD_SPACE_LOCAL = 0,
    HD_SPACE_GLOBAL = 1,
    HD_SPACE_PARENT = 2,
    HD_SPACE_SCREEN = 3,
};

// ═══════════════════════════════════════════════════════════════
// HDEObject - base editor object
// ═══════════════════════════════════════════════════════════════

class HDEObject {
public:
    std::string name;
    bool selected = false;
    bool marked = false;
    bool active = true;
    HDMat4 transform;
    HDMat4 freezeTransform;
    HDBounds bounds;

    virtual ~HDEObject() {}

    virtual void OnRegister() {}
    virtual void OnUnregister() {}
    virtual void OnActivate() {}
    virtual void OnDeactivate() {}
    virtual void OnSelect() {}
    virtual void OnDeselect() {}
    virtual void OnDelete() {}
    virtual void OnClone() {}
    virtual void OnParent(HDMat4& parentTransform) {}
    virtual void OnTransform(const HDMat4& newTransform) {}
    virtual void OnBeginTransform() {}
    virtual void OnEndTransform(const HDMat4& finalTransform) {}
    virtual void OnCancelTransform() {}
    virtual void OnZeroTransform() {}
    virtual void OnFreezeTransform() {}
    virtual void OnLocal(HDMat4& localMatrix) {}
    virtual void OnOrigin(HDBounds& outBounds) {}
    virtual void OnBounds(HDBounds& outBounds) {}
    virtual void OnShowProps(class HDEProper* panel) {}
    virtual void OnBeginProps() {}
    virtual void OnEndProps() {}
    virtual void OnRender() {}
    virtual void OnRenderPick() {}
    virtual const char* OnSelectName() { return name.c_str(); }

    bool IsActive() const { return active; }
    void Mark() { marked = true; }
    void Register() { OnRegister(); }
    void Unregister() { OnUnregister(); }
};

// ═══════════════════════════════════════════════════════════════
// HDEMode - editor mode (select, translate, rotate, paint)
// ═══════════════════════════════════════════════════════════════

class HDEMode {
public:
    std::vector<HDEObject*> selection;
    HDEModeType type = HD_MODE_SELECT;
    HDTransformSpace space = HD_SPACE_LOCAL;

    virtual ~HDEMode() {}

    virtual void OnActivate() {}
    virtual void OnDeactivate() {}
    virtual void OnRender() {}
    virtual void OnRenderCoord() {}

    // Selection
    virtual HDEObject* PickObject(int x, int y) { return nullptr; }
    virtual HDEObject* SingleSelection() {
        return selection.empty() ? nullptr : selection[0];
    }

    void Select(HDEObject* obj) {
        if (obj && !obj->selected) {
            obj->selected = true;
            obj->OnSelect();
            selection.push_back(obj);
        }
    }

    void Deselect(HDEObject* obj) {
        if (obj && obj->selected) {
            obj->selected = false;
            obj->OnDeselect();
            auto it = std::find(selection.begin(), selection.end(), obj);
            if (it != selection.end()) selection.erase(it);
        }
    }

    void SelectAll(const std::vector<HDEObject*>& objects) {
        for (auto* obj : objects) Select(obj);
    }

    void DeselectAll() {
        for (auto* obj : selection) {
            obj->selected = false;
            obj->OnDeselect();
        }
        selection.clear();
    }

    void InverseSelection(const std::vector<HDEObject*>& objects) {
        for (auto* obj : objects) {
            if (obj->selected) Deselect(obj);
            else Select(obj);
        }
    }

    void Append(HDEObject* obj) { Select(obj); }
    void AppendChildren(HDEObject* obj) {}
    void AppendParent(HDEObject* obj) {}
    void SelectChildren(HDEObject* obj) {}
    void SelectParent(HDEObject* obj) {}
    void DeselectChildren(HDEObject* obj) {}
    void DeselectParent(HDEObject* obj) {}

    // Transform
    virtual void BeginTransform() {}
    virtual void Transform(const HDMat4& delta) {}
    virtual void EndTransform(const HDMat4& finalTransform) {}
    virtual void CancelTransform() {}
    virtual void ZeroTransform() {}
    virtual void FreezeTransform() {}

    void SelectionLocal(HDMat4& outMatrix) {
        if (!selection.empty()) {
            outMatrix = selection[0]->transform;
        }
    }

    HDFloat3 SelectionOrigin() {
        if (selection.empty()) return {0, 0, 0};
        HDBounds b;
        for (auto* obj : selection) obj->OnBounds(b);
        return b.Center();
    }

    HDBounds SelectionBounds() {
        HDBounds b;
        for (auto* obj : selection) obj->OnBounds(b);
        return b;
    }

    void AlignRotation() {}
    void AlignPosition() {}

    void CloneSelected() {}
    void DeleteSelected() {
        for (auto* obj : selection) {
            obj->OnDelete();
        }
        selection.clear();
    }

    void Clear() {
        DeselectAll();
    }
};

// ═══════════════════════════════════════════════════════════════
// HDETool - editor tool (for viewport interaction)
// ═══════════════════════════════════════════════════════════════

class HDETool {
public:
    virtual ~HDETool() {}

    virtual int OnBegin(int x, int y, int button) { return 0; }
    virtual void OnEnd(int x, int y, int button) {}
    virtual void OnMove(int x, int y, int button) {}
    virtual int OnScan(int x, int y, int button) { return 0; }
    virtual void OnCancel() {}
    virtual void OnClick(int x, int y, int button) {}
    virtual void OnScroll(int x, int y, int delta) {}
    virtual void OnModeChanged() {}
    virtual int OnPop() { return 0; }
    virtual void OnRenderScan() {}
};

// ═══════════════════════════════════════════════════════════════
// HDEAction - undo/redo action
// ═══════════════════════════════════════════════════════════════

class HDEAction {
public:
    virtual ~HDEAction() {}
    virtual void Undo() {}
    virtual void Redo() {}
};

// ═══════════════════════════════════════════════════════════════
// HDEHistory - undo/redo history
// ═══════════════════════════════════════════════════════════════

class HDEHistory {
public:
    std::vector<std::unique_ptr<HDEAction>> actions;
    int position = 0;
    int maxActions = 100;
    bool blocked = false;

    HDEHistory(int maxActions = 100) : maxActions(maxActions) {}

    void Begin() {
        // Start recording actions
    }

    void End() {
        // Stop recording
    }

    void Action(HDEAction* action) {
        if (blocked) {
            delete action;
            return;
        }

        // Remove any redo actions
        if (position < (int)actions.size()) {
            actions.resize(position);
        }

        actions.push_back(std::unique_ptr<HDEAction>(action));
        position = (int)actions.size();

        // Trim if too many
        if ((int)actions.size() > maxActions) {
            actions.erase(actions.begin());
            position--;
        }
    }

    void Undo() {
        if (position <= 0) return;
        position--;
        if (position < (int)actions.size()) {
            actions[position]->Undo();
        }
    }

    void Redo() {
        if (position >= (int)actions.size()) return;
        actions[position]->Redo();
        position++;
    }

    void Clear() {
        actions.clear();
        position = 0;
    }
};

// ═══════════════════════════════════════════════════════════════
// HDESetup - editor initialization
// ═══════════════════════════════════════════════════════════════

class HDESetup {
public:
    static bool Initialize() {
        // Initialize editor systems
        return true;
    }

    static void Shutdown() {
        // Cleanup
    }
};

// ═══════════════════════════════════════════════════════════════
// HDELight - editor light
// ═══════════════════════════════════════════════════════════════

class HDELight {
public:
    HDFloat3 position = {0, 10, 0};
    HDFloat3 color = {1, 1, 1};
    float intensity = 1.0f;
    float range = 50.0f;

    void Register() {}
    void Unregister() {}
    void Commit() {}
    void FrameInteractions(float dt) {}
};

// ═══════════════════════════════════════════════════════════════
// HDEEvent - event system
// ═══════════════════════════════════════════════════════════════

class HDEvent {
public:
    std::vector<std::function<void(uint32_t)>> handlers;

    void Notify(uint32_t eventId) {
        for (auto& handler : handlers) {
            handler(eventId);
        }
    }

    void Attach(std::function<void(uint32_t)> handler) {
        handlers.push_back(handler);
    }
};

// ═══════════════════════════════════════════════════════════════
// HDEUpdate - update system
// ═══════════════════════════════════════════════════════════════

class HDEUpdate {
public:
    static void Register(std::function<void(float)> callback) {}
    static void Unregister(std::function<void(float)> callback) {}
};

// ═══════════════════════════════════════════════════════════════
// HDEProper - editor property panel binding
// ═══════════════════════════════════════════════════════════════

class HDEProper {
public:
    void AddTool(const std::string& label, HDETool* tool, int flags = 0) {}
};

// ═══════════════════════════════════════════════════════════════
// HDEVarCounter - auto-incrementing counter
// ═══════════════════════════════════════════════════════════════

class HDEVarCounter {
public:
    std::string prefix;
    int current = 0;

    HDEVarCounter(const std::string& prefix) : prefix(prefix) {}

    int Generate() {
        return current++;
    }
};

// ═══════════════════════════════════════════════════════════════
// HDESerial - serialization registry
// ═══════════════════════════════════════════════════════════════

class HDESerial {
public:
    std::string className;

    HDESerial(const std::string& className) : className(className) {}
    virtual ~HDESerial() {}

    virtual void Register() {}
    virtual void Unregister() {}
};

// ═══════════════════════════════════════════════════════════════
// Global editor functions (match original hdE* functions)
// ═══════════════════════════════════════════════════════════════

// Editor state
inline bool hdESetup() { return true; }
inline void hdERender() {}
inline void hdECommit() {}
inline void hdEViewCommit() {}
inline void hdEContentUpdated() {}
inline void hdEViewUpdated() {}
inline void hdEReprop() {}

// Selection
inline void hdESelectAll() {}
inline void hdEDeselectAll() {}
inline void hdEInverseSelection() {}
inline void hdESelectParent() {}
inline void hdESelectChildren() {}
inline void hdEDeselectParent() {}
inline void hdEDeselectChildren() {}
inline void hdEAppendParent() {}
inline void hdEAppendChildren() {}

// Transform
inline void hdEAlignRotation() {}
inline void hdEAlignPosition() {}
inline void hdEZeroTransform() {}
inline void hdEFreezeTransform() {}

// History
inline void hdEUndo() {}
inline void hdERedo() {}
inline void hdEClearHistory() {}
inline void hdEBlockHistory(int blocks) {}

// Actions
inline void hdEAction(HDEAction* action) {}
inline void hdECreateAction(HDEObject* obj, int type) {}
inline void hdESelectAction(HDEObject* obj) {}
inline void hdEDeselectAction(HDEObject* obj) {}
inline void hdEDeleteAction(HDEObject* obj) {}
inline void hdECreateBegin() {}
inline void hdECreateEnd() {}

// File
inline void hdESerialLoad(HDData* data, float a, float b) {}
inline void hdESerialSave(HDData* data) {}

// View
inline HDEView* hdEViewPtr = nullptr;
inline void hdEViewLoad(HDData* data) {}
inline void hdEViewSave(HDData* data) {}
inline void hdEViewBind(HDEView* view) { hdEViewPtr = view; }

// Variable system
inline void hdEVarLoad(HDData* data) {}
inline void hdEVarSave(HDData* data) {}
inline void hdEVarReset() {}

// Resource
inline void hdEResourceInit() {}
inline void hdEResourceReset() {}
inline void hdEResourceDestroy() {}

// Mode
inline int hdEToolMode(int mode) { return mode; }
inline void hdEModeBind(HDEMode* mode) {}

// Instance
inline void hdEInstanceClear() {}

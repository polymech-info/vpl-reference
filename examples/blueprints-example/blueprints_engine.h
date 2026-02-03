#pragma once

#include "core/graph_state.h"
#include "utilities/uuid_generator.h"
#include "utilities/uuid_id_manager.h"
#include "types.h"
#include <string>
#include <map>

namespace ed = ax::NodeEditor;

/**
 * BlueprintsEngine - Core graph engine without UI dependencies
 * 
 * This class contains all the core graph manipulation, validation,
 * and file I/O logic. It can be used in both GUI and CLI contexts.
 * 
 * Responsibilities:
 * - Graph state management (via GraphState)
 * - File I/O (load/save graphs)
 * - Graph validation
 * - UUID generation and management
 * - Node/Link/Pin lookups
 * - Graph execution logic (headless)
 * 
 * Does NOT contain:
 * - ImGui/rendering code
 * - Editor context
 * - UI state
 * - Visual styling
 */
class BlueprintsEngine
{
public:
    BlueprintsEngine();
    virtual ~BlueprintsEngine() = default;
    
    // ========================================================================
    // Core Graph Operations
    // ========================================================================
    
    /**
     * Load graph from file
     * @param filename Path to graph JSON file
     * @return true if loaded successfully
     */
    virtual bool LoadGraph(const std::string& filename);
    
    /**
     * Save graph to file
     * @param filename Path to save graph JSON file
     * @return true if saved successfully
     */
    virtual bool SaveGraph(const std::string& filename);
    
    /**
     * Validate graph structure
     * @return true if graph is valid (no broken links, no cycles, etc.)
     */
    bool ValidateGraph();
    
    /**
     * Execute graph (headless mode)
     * Processes all nodes in topological order
     * @return true if execution completed without errors
     */
    bool ExecuteGraph();
    
    /**
     * Get graph information
     * @return Map of info: {"nodes": count, "links": count, "types": {...}}
     */
    std::map<std::string, std::string> GetGraphInfo() const;
    
    /**
     * Export graph to different format
     * @param format Export format ("json", "xml", "yaml", "dot")
     * @return Exported string, or empty string on error
     */
    std::string ExportGraph(const std::string& format) const;
    
    // ========================================================================
    // ID Management
    // ========================================================================
    
    int GetNextId();
    ed::LinkId GetNextLinkId();
    
    // UUID generation (32-bit)
    uint32_t GenerateRandomUuid();
    uint32_t GenerateSequentialUuid();
    std::string UuidToHexString(uint32_t uuid);
    uint32_t HexStringToUuid(const std::string& hexString);
    
    // UUID generation (64-bit)
    Uuid64 GenerateRandomUuid64();
    Uuid64 GenerateSequentialUuid64();
    std::string UuidToHexString64(const Uuid64& uuid);
    Uuid64 HexStringToUuid64(const std::string& hexString);
    
    // Standard UUID format
    std::string UuidToStandardString(const Uuid64& uuid);
    Uuid64 StandardStringToUuid(const std::string& uuidStr, bool takeLast64 = true);
    
    UuidGenerator& GetUuidGenerator() { return m_UuidGenerator; }
    UuidIdManager& GetUuidIdManager() { return m_UuidIdManager; }
    
    // ========================================================================
    // Node/Link/Pin Queries
    // ========================================================================
    
    Node* FindNode(ed::NodeId id);
    Link* FindLink(ed::LinkId id);
    Pin* FindPin(ed::PinId id);
    
    // ========================================================================
    // Validation Helpers
    // ========================================================================
    
    bool IsPinLinked(ed::PinId id);
    bool CanCreateLink(Pin* a, Pin* b);
    bool IsLinkDuplicate(ed::PinId startPinId, ed::PinId endPinId);
    Link* FindLinkConnectedToPin(ed::PinId pinId);
    
    // ========================================================================
    // Container Management
    // ========================================================================
    
    RootContainer* GetActiveRootContainer() const;
    RootContainer* AddRootContainer(const std::string& filename);
    void RemoveRootContainer(RootContainer* container);
    void SetActiveRootContainer(RootContainer* container);
    Container* FindContainerForNode(ed::NodeId nodeId);
    
    // ========================================================================
    // Core State Access
    // ========================================================================
    
    GraphState& GetGraphState() { return m_GraphState; }
    const GraphState& GetGraphState() const { return m_GraphState; }
    
    // ========================================================================
    // Configuration
    // ========================================================================
    
    void SetGraphFilename(const std::string& filename) { m_GraphFilename = filename; }
    const std::string& GetGraphFilename() const { return m_GraphFilename; }
    
    // ========================================================================
    // Error Reporting (for CLI use)
    // ========================================================================
    
    const std::string& GetLastError() const { return m_LastError; }
    
protected:
    // Core state
    GraphState        m_GraphState;     // Central graph data management
    UuidGenerator     m_UuidGenerator;  // UUID generation
    UuidIdManager     m_UuidIdManager;  // UUID <-> Runtime ID mapping
    std::string       m_GraphFilename;  // Current graph file
    std::string       m_LastError;      // Last error message (for CLI)
    
    // Helper methods for subclasses
    void SetError(const std::string& error) { m_LastError = error; }
    void ClearError() { m_LastError.clear(); }
    
    // Internal validation helpers
    bool ValidateNodeConnections();
    bool ValidateNoCycles();
    bool ValidatePinTypes();
    
    // Internal execution helpers
    std::vector<Node*> GetExecutionOrder();
    bool ExecuteNode(Node* node);
};


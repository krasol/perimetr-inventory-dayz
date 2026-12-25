modded class ItemBase
{
    int PIM_StashToken;
}
class PIM_Pockets extends FirstAidKit
{
    override bool CanPutInCargo(EntityAI parent) { return false; }
    override bool CanPutIntoHands(EntityAI parent) { return false; }
    override bool CanDetachAttachment(EntityAI parent) { return false; }
}

class PIM_Point
{
    vector Position;
    float Radius = 4;
    vector HalfExtents;
    float Direction;
    bool SpawnCrate = true;
}

class PIM_Settings
{
    ref array<ref PIM_Point> AccessPoints = new array<ref PIM_Point>;
    vector VaultPosition = "32 -150 32";
}

class PIM_AccessPoint extends WoodenCrate
{
    override void EEInit()
    {
        super.EEInit();
        SetAllowDamage(false);
    }

    override void SetActions() {}
    override bool IsInventoryVisible() { return false; }
    override bool CanDisplayCargo() { return false; }
    override bool CanPutInCargo(EntityAI parent) { return false; }
    override bool CanPutIntoHands(EntityAI parent) { return false; }
    override bool CanPutAsAttachment(EntityAI parent) { return false; }
    override bool CanReceiveItemIntoCargo(EntityAI item) { return false; }
}

class PIM_Vault extends UndergroundStash
{
    string PIM_Owner;
    bool PIM_Transfer;

    override void EEInit()
    {
        super.EEInit();
        SetAllowDamage(false);
    }

    override void SetActions() {}
    override bool CanPutAsAttachment(EntityAI parent) { return false; }
    override bool CanReceiveItemIntoCargo(EntityAI item)
    {
        return g_Game.IsServer() && PIM_Transfer && super.CanReceiveItemIntoCargo(item);
    }

    override bool CanSwapItemInCargo(EntityAI child_entity, EntityAI new_entity)
    {
        return g_Game.IsServer() && PIM_Transfer && super.CanSwapItemInCargo(child_entity, new_entity);
    }

    override bool CanReleaseCargo(EntityAI cargo)
    {
        return g_Game.IsServer() && PIM_Transfer;
    }

    override void OnStoreSave(ParamsWriteContext ctx)
    {
        super.OnStoreSave(ctx);
        ctx.Write(PIM_Owner);
    }

    override bool OnStoreLoad(ParamsReadContext ctx, int version)
    {
        if (!super.OnStoreLoad(ctx, version))
            return false;
        return ctx.Read(PIM_Owner) && PIM_Owner != "";
    }

    override void EEOnAfterLoad()
    {
        super.EEOnAfterLoad();
        if (g_Game.IsServer())
            PIM_Service.Register(this);
    }
}

class PIM_Service
{
    static const string SETTINGS = "$profile:PerimetrInventory.json";
    protected static ref PIM_Settings s_Settings;
    protected static ref map<string, PIM_Vault> s_Vaults = new map<string, PIM_Vault>;
    protected static bool s_PointsSpawned;
    protected static int s_NextStashToken;
    protected static bool s_MissingTypeReported;

    static void Init()
    {
        if (s_Settings)
            return;

        string error;
        if (!FileExist(SETTINGS))
        {
            s_Settings = new PIM_Settings;
            if (!JsonFileLoader<PIM_Settings>.SaveFile(SETTINGS, s_Settings, error))
                Print("[PerimetrInventory] " + error);
        }
        else if (!JsonFileLoader<PIM_Settings>.LoadFile(SETTINGS, s_Settings, error))
        {
            Print("[PerimetrInventory] " + error);
            s_Settings = new PIM_Settings;
        }

        if (!s_Settings)
            s_Settings = new PIM_Settings;
        if (!s_Settings.AccessPoints)
            s_Settings.AccessPoints = new array<ref PIM_Point>;

        foreach (PIM_Point point : s_Settings.AccessPoints)
        {
            if (point && point.Position[1] == 0)
                point.Position[1] = g_Game.SurfaceY(point.Position[0], point.Position[2]);
        }
    }

    static void SpawnPoints()
    {
        Init();
        if (s_PointsSpawned)
            return;
        s_PointsSpawned = true;

        foreach (PIM_Point point : s_Settings.AccessPoints)
        {
            if (!point || !point.SpawnCrate || (point.Radius <= 0 && !IsBox(point)))
                continue;
            Object terminal = g_Game.CreateObjectEx("PIM_AccessPoint", point.Position, ECE_SETUP | ECE_KEEPHEIGHT | ECE_NOSURFACEALIGN | ECE_NOPERSISTENCY_WORLD);
            if (terminal)
                terminal.SetOrientation(Vector(point.Direction, 0, 0));
        }
    }

    static bool HasAccess(PlayerBase player)
    {
        if (!player || !player.IsAlive() || !player.CanManipulateInventory() || player.IsInventorySoftLocked())
            return false;
        Init();

        foreach (PIM_Point point : s_Settings.AccessPoints)
        {
            if (point && Contains(point, player.GetPosition()))
                return true;
        }
        return false;
    }

    protected static bool IsBox(PIM_Point point)
    {
        return point.HalfExtents[0] > 0 && point.HalfExtents[1] > 0 && point.HalfExtents[2] > 0;
    }

    protected static bool Contains(PIM_Point point, vector position)
    {
        if (!IsBox(point))
            return point.Radius > 0 && vector.Distance(position, point.Position) <= point.Radius;

        vector delta = position - point.Position;
        float angle = point.Direction * Math.DEG2RAD;
        float cos = Math.Cos(angle);
        float sin = Math.Sin(angle);
        float localX = delta[0] * cos - delta[2] * sin;
        float localZ = delta[0] * sin + delta[2] * cos;
        return Math.AbsFloat(localX) <= point.HalfExtents[0] && Math.AbsFloat(delta[1]) <= point.HalfExtents[1] && Math.AbsFloat(localZ) <= point.HalfExtents[2];
    }

    static void Register(PIM_Vault vault)
    {
        if (!vault || vault.PIM_Owner == "")
            return;
        if (s_Vaults.Get(vault.PIM_Owner) && s_Vaults.Get(vault.PIM_Owner) != vault)
        {
            Print("[PerimetrInventory] Duplicate vault owner in world storage");
            return;
        }
        s_Vaults.Set(vault.PIM_Owner, vault);
        vault.SetLifetime(31536000);
    }

    static PIM_Vault VaultFor(string owner)
    {
        if (owner == "")
            return null;
        PIM_Vault vault = s_Vaults.Get(owner);
        if (!vault)
        {
            Init();
            vault = PIM_Vault.Cast(g_Game.CreateObjectEx("PIM_Vault", s_Settings.VaultPosition, ECE_SETUP | ECE_KEEPHEIGHT | ECE_NOSURFACEALIGN | ECE_NOLIFETIME));
            if (vault && g_Game.IsMultiplayer() && !vault.GetEconomyProfile())
            {
                if (!s_MissingTypeReported)
                {
                    Print("[PerimetrInventory] PIM_Vault is missing from the mission Central Economy types");
                    s_MissingTypeReported = true;
                }
                g_Game.ObjectDelete(vault);
                return null;
            }
            if (vault)
            {
                vault.PIM_Owner = owner;
                Register(vault);
            }
        }
        return vault;
    }

    static PIM_State Snapshot(PlayerBase player, PIM_Vault vault, int request, int result)
    {
        PIM_State state = new PIM_State;
        state.Request = request;
        state.Result = result;
        state.Health = player.GetHealth01("", "");
        state.Water = player.GetStatWater().Get() / PlayerConstants.SL_WATER_MAX;
        state.Energy = player.GetStatEnergy().Get() / PlayerConstants.SL_ENERGY_MAX;
        if (!vault)
            return state;
        CargoBase cargo = vault.GetInventory().GetCargo();
        if (!cargo)
            return state;

        state.Available = true;
        state.Width = cargo.GetWidth();
        state.Height = cargo.GetHeight();
        for (int i = 0; i < cargo.GetItemCount(); i++)
        {
            EntityAI entity = cargo.GetItem(i);
            if (!entity)
                continue;
            PIM_Entry entry = new PIM_Entry;
            entry.Capture(entity);
            cargo.GetItemRowCol(i, entry.Row, entry.Column);
            if (g_Game.IsMultiplayer())
            {
                ItemBase savedItem = ItemBase.Cast(entity);
                if (!savedItem)
                    continue;
                if (!savedItem.PIM_StashToken)
                    savedItem.PIM_StashToken = ++s_NextStashToken;
                entry.NetLow = savedItem.PIM_StashToken;
                entry.NetHigh = -1;
                entry.ItemObject = null;
            }
            state.Items.Insert(entry);
        }
        return state;
    }

    static bool IsCargo(InventoryLocation location)
    {
        return location.GetType() == InventoryLocationType.CARGO || location.GetType() == InventoryLocationType.PROXYCARGO;
    }

    static bool PlayerSource(PlayerBase player, EntityAI item, InventoryLocation location, int kind)
    {
        EntityAI parent = location.GetParent();
        if (kind == PIM_Endpoint.EQUIP)
            return parent == player && location.GetType() == InventoryLocationType.ATTACHMENT;
        if (kind != PIM_Endpoint.CARGO || !IsCargo(location) || !parent || item.GetHierarchyRootPlayer() != player)
            return false;
        InventoryLocation container = new InventoryLocation;
        return parent.GetInventory().GetCurrentInventoryLocation(container) && container.GetType() == InventoryLocationType.ATTACHMENT && container.GetParent() == player;
    }

    static bool SameNet(EntityAI item, int low, int high)
    {
        int itemLow;
        int itemHigh;
        item.GetNetworkID(itemLow, itemHigh);
        return (low != 0 || high != 0) && itemLow == low && itemHigh == high;
    }

    static EntityAI FindInCargo(CargoBase cargo, int low, int high)
    {
        if (!cargo)
            return null;
        for (int i = 0; i < cargo.GetItemCount(); i++)
        {
            EntityAI item = cargo.GetItem(i);
            if (item && SameNet(item, low, high))
                return item;
        }
        return null;
    }

    static EntityAI FindVaultItem(CargoBase cargo, int token)
    {
        if (!cargo || token <= 0)
            return null;
        for (int i = 0; i < cargo.GetItemCount(); i++)
        {
            ItemBase item = ItemBase.Cast(cargo.GetItem(i));
            if (item && item.PIM_StashToken == token)
                return item;
        }
        return null;
    }

    static EntityAI ItemAt(CargoBase cargo, int row, int column, EntityAI moving)
    {
        for (int i = 0; i < cargo.GetItemCount(); i++)
        {
            int itemRow;
            int itemCol;
            int width;
            int height;
            EntityAI item = cargo.GetItem(i);
            if (!item || item == moving)
                continue;
            cargo.GetItemRowCol(i, itemRow, itemCol);
            cargo.GetItemSize(i, width, height);
            if (row >= itemRow && row < itemRow + height && column >= itemCol && column < itemCol + width)
                return item;
        }
        return null;
    }

    static bool Commit(InventoryLocation source, InventoryLocation dest, EntityAI stack, bool fromVault, bool toVault)
    {
        if (stack)
        {
            EntityAI item = source.GetItem();
            if (!GameInventory.LocationCanRemoveEntity(source) || !stack.CanBeCombined(item, true))
                return false;
            stack.CombineItemsEx(item, true);
            return true;
        }

        if (!GameInventory.LocationCanMoveEntity(source, dest))
            return false;

        bool multiplayer = g_Game.IsMultiplayer();
        bool crossesVault = fromVault != toVault;
        EntityAI moving = source.GetItem();

        // The hidden vault is outside the network bubble. Re-register the same
        // entity at its new parent instead of sending a move with a missing parent.
        bool moved = GameInventory.LocationSyncMoveEntity(source, dest);
        if (multiplayer && moved)
        {
            if (crossesVault)
            {
                if (toVault)
                    g_Game.RemoteObjectTreeDelete(moving);
                g_Game.RemoteObjectTreeCreate(moving);
            }
            else if (!fromVault && !toVault)
                InventoryInputUserData.SendServerMove(null, InventoryCommandType.SYNC_MOVE, source, dest);
        }
        return moved;
    }

    static int Move(PlayerBase player, PIM_Vault vault, PIM_Move move, EntityAI localItem = null)
    {
        if (!player.IsAlive() || !player.CanManipulateInventory() || player.IsInventorySoftLocked())
            return PIM_Protocol.REFUSED;
        bool touchesVault = move.SourceKind == PIM_Endpoint.STASH || move.TargetKind == PIM_Endpoint.STASH;
        if (touchesVault && (!vault || !HasAccess(player)))
            return PIM_Protocol.DENIED;

        EntityAI item = localItem;
        if (g_Game.IsMultiplayer())
        {
            if (move.SourceKind == PIM_Endpoint.STASH)
                item = FindVaultItem(vault.GetInventory().GetCargo(), move.SourceLow);
            else
                item = EntityAI.Cast(g_Game.GetObjectByNetworkId(move.SourceLow, move.SourceHigh));
        }
        if (!item || !item.GetInventory() || item.GetInventory().IsInventoryLocked())
            return PIM_Protocol.REFUSED;

        InventoryLocation src = new InventoryLocation;
        if (!item.GetInventory().GetCurrentInventoryLocation(src))
            return PIM_Protocol.REFUSED;
        if (move.SourceKind == PIM_Endpoint.STASH)
        {
            if (src.GetParent() != vault || !IsCargo(src))
                return PIM_Protocol.REFUSED;
        }
        else if (!PlayerSource(player, item, src, move.SourceKind))
            return PIM_Protocol.REFUSED;

        InventoryLocation dst = new InventoryLocation;
        EntityAI stack;
        if (move.TargetKind == PIM_Endpoint.EQUIP)
        {
            if (move.Merge || !InventorySlots.IsSlotIdValid(move.SlotId) || !player.GetInventory().HasAttachmentSlot(move.SlotId))
                return PIM_Protocol.REFUSED;
            dst.SetAttachment(player, item, move.SlotId);
        }
        else
        {
            EntityAI target;
            if (move.TargetKind == PIM_Endpoint.STASH)
                target = vault;
            else if (move.TargetKind == PIM_Endpoint.CARGO && InventorySlots.IsSlotIdValid(move.SlotId))
            {
                target = player.GetInventory().FindAttachment(move.SlotId);
                if (g_Game.IsMultiplayer() && target && !SameNet(target, move.TargetLow, move.TargetHigh))
                    return PIM_Protocol.REFUSED;
            }
            if (!target || target == item || target.GetInventory().IsInventoryLocked())
                return PIM_Protocol.REFUSED;

            CargoBase cargo = target.GetInventory().GetCargo();
            if (!cargo || cargo.GetOwnerCargoIndex() != move.CargoIndex || move.Row < 0 || move.Column < 0 || move.Row >= cargo.GetHeight() || move.Column >= cargo.GetWidth())
                return PIM_Protocol.REFUSED;

            if (move.Merge)
            {
                stack = ItemAt(cargo, move.Row, move.Column, item);
                if (!stack || stack.GetInventory().IsInventoryLocked())
                    return PIM_Protocol.REFUSED;
            }
            dst.SetCargoAuto(cargo, item, move.Row, move.Column, move.Flip);
        }

        if (touchesVault)
            vault.PIM_Transfer = true;
        bool moved = Commit(src, dst, stack, move.SourceKind == PIM_Endpoint.STASH, move.TargetKind == PIM_Endpoint.STASH);
        if (touchesVault)
            vault.PIM_Transfer = false;
        if (moved)
            return PIM_Protocol.MOVED;
        return PIM_Protocol.REFUSED;
    }
}

modded class PlayerBase
{
    ref PIM_State PIM_ClientState;
    ref PIM_State PIM_ClientReceipt;
    protected int m_PIM_LastQuery;

    protected PIM_Vault PIM_AccessVault()
    {
        if (IsAlive() && !FindAttachmentBySlotName("PIM_Pockets"))
            GetInventory().CreateAttachment("PIM_Pockets");
        if (!PIM_Service.HasAccess(this))
            return null;
        PlayerIdentity identity = GetIdentity();
        if (identity)
            return PIM_Service.VaultFor(identity.GetPlainId());
        if (!g_Game.IsMultiplayer())
            return PIM_Service.VaultFor("offline");
        return null;
    }

    void PIM_Query()
    {
        if (!g_Game.IsMultiplayer())
        {
            PIM_Service.SpawnPoints();
            PIM_ClientState = PIM_Service.Snapshot(this, PIM_AccessVault(), 0, PIM_Protocol.IDLE);
            return;
        }
        ScriptRPC rpc = new ScriptRPC;
        rpc.Send(this, PIM_Protocol.QUERY, true, null);
    }

    void PIM_Request(PIM_Move move, EntityAI localItem)
    {
        if (!g_Game.IsMultiplayer())
        {
            PIM_Vault vault = PIM_AccessVault();
            int result = PIM_Service.Move(this, vault, move, localItem);
            PIM_ClientState = PIM_Service.Snapshot(this, vault, move.Request, result);
            PIM_ClientReceipt = PIM_ClientState;
            return;
        }
        ScriptRPC rpc = new ScriptRPC;
        move.Write(rpc);
        rpc.Send(this, PIM_Protocol.MOVE, true, null);
    }

    protected void PIM_Send(PlayerIdentity identity, PIM_Vault vault, int request, int result)
    {
        ScriptRPC rpc = new ScriptRPC;
        PIM_State state = PIM_Service.Snapshot(this, vault, request, result);
        state.Write(rpc);
        rpc.Send(this, PIM_Protocol.STATE, true, identity);
    }

    override void OnRPC(PlayerIdentity sender, int rpc_type, ParamsReadContext ctx)
    {
        if (rpc_type == PIM_Protocol.STATE)
        {
            if (!g_Game.IsServer() && this == PlayerBase.Cast(g_Game.GetPlayer()))
            {
                PIM_State state = new PIM_State;
                if (state.Read(ctx))
                {
                    PIM_ClientState = state;
                    if (state.Request > 0)
                        PIM_ClientReceipt = state;
                }
            }
            return;
        }
        if (rpc_type != PIM_Protocol.QUERY && rpc_type != PIM_Protocol.MOVE)
        {
            super.OnRPC(sender, rpc_type, ctx);
            return;
        }

        PlayerIdentity owner = GetIdentity();
        if (!g_Game.IsServer() || !owner || !sender || sender.GetId() != owner.GetId())
            return;

        int now = g_Game.GetTime();
        if (rpc_type == PIM_Protocol.QUERY)
        {
            if (m_PIM_LastQuery && now - m_PIM_LastQuery < 450)
                return;
            m_PIM_LastQuery = now;
            PIM_Send(owner, PIM_AccessVault(), 0, PIM_Protocol.IDLE);
            return;
        }

        PIM_Move move = new PIM_Move;
        if (!move.Read(ctx) || move.Request <= 0)
            return;
        PIM_Vault vault = PIM_AccessVault();
        int result = PIM_Service.Move(this, vault, move);
        PIM_Send(owner, vault, move.Request, result);
    }
}















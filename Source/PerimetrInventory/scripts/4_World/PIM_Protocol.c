enum PIM_Endpoint
{
    CARGO = 1,
    EQUIP,
    STASH
}

class PIM_Protocol
{
    static const int QUERY = 19430801;
    static const int MOVE = 19430802;
    static const int STATE = 19430803;
    static const int IDLE = 0;
    static const int MOVED = 1;
    static const int REFUSED = 2;
    static const int DENIED = 3;
}

class PIM_Entry
{
    EntityAI ItemObject;
    string TypeName;
    string Label;
    string CountLabel;
    int NetLow;
    int NetHigh;
    int Row;
    int Column;
    int Width;
    int Height;
    bool Flipped;
    float Condition;

    void Capture(EntityAI entity)
    {
        ItemObject = entity;
        entity.GetNetworkID(NetLow, NetHigh);
        TypeName = entity.GetType();
        Label = entity.GetDisplayName();
        if (g_Game.IsMultiplayer() && !g_Game.IsServer())
            Condition = 1.0 - Math.Clamp(entity.GetHealthLevel(), 0, 4) / 4.0;
        else
            Condition = entity.GetHealth01("", "");
        Magazine magazine = Magazine.Cast(entity);
        if (magazine)
            CountLabel = magazine.GetAmmoCount().ToString();
        else
        {
            ItemBase item = ItemBase.Cast(entity);
            if (item && item.HasQuantity() && item.GetQuantityMax() > 1)
            {
                if (item.IsLiquidContainer() || item.IsFood())
                    CountLabel = Math.Round(100 * item.GetQuantity() / item.GetQuantityMax()).ToString() + "%";
                else
                    CountLabel = Math.Ceil(item.GetQuantity()).ToString();
            }
        }
        Width = 1;
        Height = 1;
        g_Game.GetInventoryItemSize(InventoryItem.Cast(entity), Width, Height);
        Width = Math.Max(1, Width);
        Height = Math.Max(1, Height);
        Flipped = entity.GetInventory().GetFlipCargo();
    }

    int Columns(bool flip)
    {
        if (flip)
            return Height;
        return Width;
    }

    int Rows(bool flip)
    {
        if (flip)
            return Width;
        return Height;
    }

    void Write(ScriptRPC rpc)
    {
        rpc.Write(TypeName);
        rpc.Write(Label);
        rpc.Write(CountLabel);
        rpc.Write(NetLow);
        rpc.Write(NetHigh);
        rpc.Write(Row);
        rpc.Write(Column);
        rpc.Write(Width);
        rpc.Write(Height);
        rpc.Write(Flipped);
        rpc.Write(Condition);
    }

    bool Read(ParamsReadContext ctx)
    {
        return ctx.Read(TypeName) && ctx.Read(Label) && ctx.Read(CountLabel) && ctx.Read(NetLow) && ctx.Read(NetHigh) && ctx.Read(Row) && ctx.Read(Column) && ctx.Read(Width) && ctx.Read(Height) && ctx.Read(Flipped) && ctx.Read(Condition);
    }

    string Stamp()
    {
        return string.Format("%1/%2/%3/%4/%5/%6/%7;", NetLow, NetHigh, Row, Column, Flipped, CountLabel, Math.Round(Condition * 100));
    }
}

class PIM_Move
{
    int Request;
    int SourceKind;
    int SourceLow;
    int SourceHigh;
    int TargetKind;
    int SlotId;
    int TargetLow;
    int TargetHigh;
    int CargoIndex;
    int Row;
    int Column;
    bool Flip;
    bool Merge;

    void Write(ScriptRPC rpc)
    {
        rpc.Write(Request);
        rpc.Write(SourceKind);
        rpc.Write(SourceLow);
        rpc.Write(SourceHigh);
        rpc.Write(TargetKind);
        rpc.Write(SlotId);
        rpc.Write(TargetLow);
        rpc.Write(TargetHigh);
        rpc.Write(CargoIndex);
        rpc.Write(Row);
        rpc.Write(Column);
        rpc.Write(Flip);
        rpc.Write(Merge);
    }

    bool Read(ParamsReadContext ctx)
    {
        return ctx.Read(Request) && ctx.Read(SourceKind) && ctx.Read(SourceLow) && ctx.Read(SourceHigh) && ctx.Read(TargetKind) && ctx.Read(SlotId) && ctx.Read(TargetLow) && ctx.Read(TargetHigh) && ctx.Read(CargoIndex) && ctx.Read(Row) && ctx.Read(Column) && ctx.Read(Flip) && ctx.Read(Merge);
    }
}

class PIM_State
{
    int Request;
    int Result;
    bool Available;
    float Health;
    float Water;
    float Energy;
    int Width;
    int Height;
    ref array<ref PIM_Entry> Items = new array<ref PIM_Entry>;

    void Write(ScriptRPC rpc)
    {
        rpc.Write(Request);
        rpc.Write(Result);
        rpc.Write(Available);
        rpc.Write(Health);
        rpc.Write(Water);
        rpc.Write(Energy);
        rpc.Write(Width);
        rpc.Write(Height);
        rpc.Write(Items.Count());
        foreach (PIM_Entry entry : Items)
            entry.Write(rpc);
    }

    bool Read(ParamsReadContext ctx)
    {
        int count;
        if (!ctx.Read(Request) || !ctx.Read(Result) || !ctx.Read(Available) || !ctx.Read(Health) || !ctx.Read(Water) || !ctx.Read(Energy) || !ctx.Read(Width) || !ctx.Read(Height) || !ctx.Read(count))
            return false;
        if (count < 0 || count > 120 || Width < 0 || Height < 0 || Width > 10 || Height > 12)
            return false;
        for (int i = 0; i < count; i++)
        {
            PIM_Entry entry = new PIM_Entry;
            if (!entry.Read(ctx))
                return false;
            Items.Insert(entry);
        }
        return true;
    }

    string Stamp()
    {
        string stamp = string.Format("%1/%2/%3;", Available, Width, Height);
        foreach (PIM_Entry entry : Items)
            stamp += entry.Stamp();
        return stamp;
    }
}



class PIM_Rect
{
    float X;
    float Y;
    float W;
    float H;

    void PIM_Rect(float x, float y, float width, float height)
    {
        X = x;
        Y = y;
        W = width;
        H = height;
    }

    bool Contains(float x, float y)
    {
        return x >= X && x < X + W && y >= Y && y < Y + H;
    }
}

class PIM_Panel
{
    int Kind;
    int SlotId = -1;
    int CargoIndex;
    EntityAI Owner;
    int Columns;
    int Rows;
    float Cell;
    ref PIM_Rect Rect;
    ref array<ref PIM_Entry> Items = new array<ref PIM_Entry>;
    ref array<ref PIM_Rect> ItemRects = new array<ref PIM_Rect>;
}

modded class InventoryMenu
{
    protected static const string GUI = "PerimetrInventory/gui/";
    protected static const int NEARBY = 4;
    protected static const int BACK = 0xff101311;
    protected static const int SURFACE = 0xff191d18;
    protected static const int GRID = 0xff141813;
    protected static const int LINE = 0xff393f34;
    protected static const int EDGE = 0xff555a46;
    protected static const int TEXT = 0xffe6dfc9;
    protected static const int MUTED = 0xffb5b79c;
    protected static const int OLIVE = 0xff929975;
    protected static const int AMBER = 0xffe7ae4b;
    protected static const int INVALID = 0xffd5836b;
    protected static const int ITEM_FILL = 0xff242b21;

    protected PlayerBase m_Player;
    protected PlayerPreviewWidget m_Preview;
    protected Widget m_Frame;
    protected Widget m_PerimetrRoot;
    protected Widget m_StockRoot;
    protected ref array<TextWidget> m_Stats = new array<TextWidget>;
    protected ref PIM_Rect m_DropRect;
    protected bool m_CustomVisible;
    protected bool m_RotateKey;
    protected bool m_DropKey;
    protected bool m_RotateInput;
    protected bool m_ReleaseQueued;
    protected Widget m_SelectionOutline;
    protected Widget m_Equipment;
    protected Widget m_MidViewport;
    protected Widget m_MidContent;
    protected Widget m_Stash;
    protected Widget m_Overlay;
    protected ref array<Widget> m_Highlight = new array<Widget>;
    protected ItemPreviewWidget m_Ghost;
    protected TextWidget m_HeaderState;
    protected TextWidget m_ItemName;

    protected ref array<ref PIM_Panel> m_Panels = new array<ref PIM_Panel>;
    protected ref map<string, EntityAI> m_Proxies = new map<string, EntityAI>;
    protected ref array<string> m_SlotNames = {"Headgear", "Mask", "PIM_Pouch", "Gloves", "Eyewear", "Vest", "Back", "Armband", "Feet", "Hips", "Shoulder", "Melee"};
    protected ref array<string> m_SlotLabels = {"ШЛЕМ", "МАСКА", "ПОДСУМОК", "ПЕРЧАТКИ", "ОЧКИ", "РАЗГРУЗКА", "РЮКЗАК", "ПОВЯЗКА", "ОБУВЬ", "ПОЯС", "ОСНОВНОЕ ОРУЖИЕ", "ВТОРОЕ ОРУЖИЕ"};

    protected ref PIM_Entry m_Dragged;
    protected ref PIM_Panel m_Origin;
    protected bool m_Flipped;
    protected bool m_PointerHeld;
    protected ref PIM_MenuInput m_Input;
    protected bool m_MouseDown;
    protected bool m_HudSuppressed;
    protected bool m_DragStarted;
    protected float m_PressX;
    protected float m_PressY;
    protected EntityAI m_SelectedEntity;
    protected int m_NextRequest;
    protected int m_Pending;
    protected ref PIM_Move m_InFlight;
    protected EntityAI m_DepositReplica;
    protected EntityAI m_MoveSource;
    protected float m_FastRefresh;
    protected bool m_StashAvailable;
    protected TextWidget m_RightHeading;
    protected ref array<EntityAI> m_Nearby = new array<EntityAI>;
    protected string m_NearbyStamp;
    protected string m_DrawnNearbyStamp;
    protected int m_NearbyRow;
    protected int m_MaxNearbyRow;
    protected float m_PreviewYaw = -12;
    protected bool m_TurnPreview;
    protected float m_TurnX;
    protected int m_LastClick;
    protected string m_LastClickKey;
    protected string m_AnchorKey;
    protected ref set<string> m_Multi = new set<string>;
    protected ref array<string> m_QuickQueue = new array<string>;
    protected float m_Await;
    protected float m_QueryIn;
    protected float m_RefreshIn;
    protected string m_PlayerStamp;
    protected string m_StashStamp;
    protected string m_Message;
    protected float m_MessageTimer;

    protected float m_ScreenW;
    protected float m_ScreenH;
    protected float m_Scale;
    protected float m_W;
    protected float m_H;
    protected float m_LeftX;
    protected float m_LeftW;
    protected float m_MidX;
    protected float m_MidW;
    protected float m_RightX;
    protected float m_RightW;
    protected float m_Top;
    protected float m_Bottom;
    protected float m_MidTop;
    protected float m_MidHeight;
    protected float m_Scroll;
    protected float m_MaxScroll;
    protected float m_InventoryCell;

    override Widget Init()
    {
        m_StockRoot = super.Init();
        layoutRoot = g_Game.GetWorkspace().CreateWidgets(GUI + "host.layout");
        layoutRoot.AddChild(m_StockRoot);
        m_StockRoot.Show(false);
        m_PerimetrRoot = Make("root", layoutRoot);
        m_PerimetrRoot.Show(false);
        m_Input = new PIM_MenuInput;
        m_Input.Menu = this;
        m_PerimetrRoot.SetHandler(m_Input);
        return layoutRoot;
    }

    override void OnShow()
    {
        super.OnShow();
        m_StockRoot.Show(false);
        m_Multi.Clear();
        m_QuickQueue.Clear();
        m_AnchorKey = "";
        m_LastClickKey = "";
        m_Player = PlayerBase.Cast(g_Game.GetPlayer());
        m_QueryIn = 0;
        m_RefreshIn = 0;
        m_Scroll = 0;
        m_NearbyRow = 0;
        m_StashAvailable = false;
        m_Nearby.Clear();
        m_Pending = 0;
        m_SelectedEntity = null;
        m_MessageTimer = 0;
        m_RotateKey = false;
        m_DropKey = false;
        m_RotateInput = false;
        if (m_Player)
        {
            m_Player.PIM_ClientState = null;
            VicinityItemManager.GetInstance().RefreshVicinityItems();
            m_NearbyStamp = RefreshNearby();
            SetCustomVisible(true);
        }
    }

    override void OnHide()
    {
        SetCustomVisible(false);
        CancelDrag();
        ClearFrame();
        m_MouseDown = false;
        if (m_Player)
            m_Player.PIM_ClientState = null;
        m_Player = null;
        super.OnHide();
    }

    protected void SetCustomVisible(bool enabled)
    {
        if (m_CustomVisible == enabled)
            return;
        m_CustomVisible = enabled;
        CancelDrag();
        m_MouseDown = (GetMouseState(MouseState.LEFT) & 0x80000000) != 0;
        m_PerimetrRoot.Show(enabled);
        m_StockRoot.Show(false);
        SetHudSuppressed(enabled);
        if (enabled)
        {
            ContextMenu menu = ContextMenu.Cast(GetContextMenu());
            if (menu)
                menu.Hide();
            ItemManager.GetInstance().HideTooltip();
            SetFocus(m_PerimetrRoot);
            BuildFrame();
            Rebuild();
        }
    }

    override bool OnController(Widget w, int control, int value)
    {
        if (m_CustomVisible)
            return false;
        return super.OnController(w, control, value);
    }

    override void Refresh()
    {
        m_RefreshIn = 0;
        super.Refresh();
    }

    protected void ClearFrame()
    {
        if (m_Frame)
            m_Frame.Unlink();
        m_Frame = null;
        m_Equipment = null;
        m_MidContent = null;
        m_Stash = null;
        m_Overlay = null;
        m_Ghost = null;
        m_SelectionOutline = null;
        m_DropRect = null;
        m_Stats.Clear();
        m_Highlight.Clear();
        m_Panels.Clear();
        foreach (string typeName, EntityAI proxy : m_Proxies)
        {
            if (proxy)
                g_Game.ObjectDelete(proxy);
        }
        m_Proxies.Clear();
    }

    protected Widget Make(string file, Widget parent)
    {
        return g_Game.GetWorkspace().CreateWidgets(GUI + file + ".layout", parent);
    }

    protected void Place(Widget widget, float x, float y, float width, float height, float parentWidth = 0, float parentHeight = 0)
    {
        if (parentWidth <= 0)
            parentWidth = m_W;
        if (parentHeight <= 0)
            parentHeight = m_H;
        widget.SetPos(x / parentWidth, y / parentHeight);
        widget.SetSize(width / parentWidth, height / parentHeight);
    }

    protected Widget Panel(Widget parent, float x, float y, float width, float height, int color, float parentWidth = 0, float parentHeight = 0)
    {
        Widget widget = Make("panel", parent);
        Place(widget, x, y, width, height, parentWidth, parentHeight);
        widget.SetColor(color);
        return widget;
    }

    protected TextWidget Label(Widget parent, string value, float x, float y, float width, float height, int color, bool bold = false)
    {
        string file = "text";
        if (bold)
            file = "heading";
        TextWidget label = TextWidget.Cast(Make(file, parent));
        Place(label, x, y, width, height);
        label.SetSort(10);
        label.SetText(value);
        label.SetColor(color);
        return label;
    }

    protected void Outline(Widget layer, float x, float y, float width, float height, int color)
    {
        Panel(layer, x, y, width, 1, color);
        Panel(layer, x, y + height - 1, width, 1, color);
        Panel(layer, x, y, 1, height, color);
        Panel(layer, x + width - 1, y, 1, height, color);
    }

    protected TextWidget Column(float x, float width, string title)
    {
        Panel(m_Frame, x, m_Top, width, m_Bottom - m_Top, SURFACE);
        Outline(m_Frame, x, m_Top, width, m_Bottom - m_Top, LINE);
        Panel(m_Frame, x + 12, m_Top + 4, width - 24, 38, 0x40363324);
        Panel(m_Frame, x + 13, m_Top + 44, width - 26, 1, EDGE);
        return Label(m_Frame, title, x + 15, m_Top + 11, width - 30, 23, TEXT, true);
    }

    protected void BuildFrame()
    {
        ClearFrame();
        layoutRoot.GetScreenSize(m_ScreenW, m_ScreenH);
        m_Scale = Math.Min(m_ScreenW / 1200, m_ScreenH / 760);
        if (m_Scale <= 0)
            m_Scale = 1;
        m_W = m_ScreenW / m_Scale;
        m_H = m_ScreenH / m_Scale;
        m_LeftX = 22;
        float usable = m_W - 68;
        m_LeftW = usable * 0.33;
        m_MidX = m_LeftX + m_LeftW + 12;
        m_MidW = usable * 0.26;
        m_RightX = m_MidX + m_MidW + 12;
        m_RightW = usable * 0.41;
        m_Top = 58;
        m_Bottom = m_H - 20;
        m_MidTop = m_Top + 52;
        m_MidHeight = m_Bottom - m_MidTop - 8;

        m_Frame = Make("layer", m_PerimetrRoot);
        Panel(m_Frame, 0, 0, m_W, m_H, BACK);
        Panel(m_Frame, 0, 0, m_W, 46, 0xff1a1b17);
        Texture(m_Frame, 0, 0, m_W, 46, 0.6);
        Panel(m_Frame, 22, 44, m_W - 44, 1, EDGE);
        Panel(m_Frame, 22, 44, 127, 2, AMBER);
        Label(m_Frame, "△  П Е Р И М Е Т Р", 24, 8, 205, 28, TEXT, true);
        Label(m_Frame, "TAB  Закрыть    R / ПРОБЕЛ  Повернуть", m_W - 270, 15, 251, 15, MUTED);
        m_HeaderState = Label(m_Frame, "", m_W * 0.5, 14, m_W * 0.28, 17, OLIVE, true);
        m_ItemName = Label(m_Frame, "", 235, 13, m_W * 0.28, 18, AMBER);
        Column(m_LeftX, m_LeftW, "ПЕРСОНАЖ");
        Column(m_MidX, m_MidW, "ИНВЕНТАРЬ");
        m_RightHeading = Column(m_RightX, m_RightW, "");

        Widget portrait = Make("layer", m_Frame);
        Place(portrait, m_LeftX + 5, m_Top + 49, m_LeftW - 10, m_Bottom - m_Top - 172);
        Texture(portrait, 0, 0, m_W, m_H, 1);
        m_Preview = PlayerPreviewWidget.Cast(Make("player", portrait));
        m_Preview.SetSize(0.97, 0.97);
        m_Preview.SetPos(0.06, 0.01);
        m_Preview.SetPlayer(m_Player);
        m_Preview.SetModelPosition("0 0 0.59");
        m_Preview.SetModelOrientation(Vector(0, m_PreviewYaw, 0));
        m_Preview.UpdateItemInHands(m_Player.GetEntityInHands());

        m_MidViewport = Make("layer", m_Frame);
        Place(m_MidViewport, m_MidX, m_MidTop, m_MidW, m_MidHeight);
        DrawStats();
        m_DropRect = new PIM_Rect(m_RightX + 13, m_Bottom - 34, m_RightW - 26, 25);
        Panel(m_Frame, m_DropRect.X, m_DropRect.Y, m_DropRect.W, m_DropRect.H, GRID);
        Outline(m_Frame, m_DropRect.X, m_DropRect.Y, m_DropRect.W, m_DropRect.H, EDGE);
        Label(m_Frame, "НА ЗЕМЛЮ   ·   перетащите предмет сюда или нажмите Delete", m_DropRect.X + 8, m_DropRect.Y + 5, m_DropRect.W - 16, 15, MUTED);
    }

    protected void Texture(Widget parent, float x, float y, float width, float height, float opacity)
    {
        ImageWidget image = ImageWidget.Cast(Make("texture", parent));
        Place(image, x, y, width, height);
        if (image.LoadImageFile(0, GUI + "wall.paa"))
            image.SetAlpha(opacity);
        else
            image.Show(false);
    }

    protected void DrawStats()
    {
        float x = m_LeftX + 10;
        float y = m_Bottom - 45;
        float width = (m_LeftW - 20) / 5;
        Panel(m_Frame, x, y, m_LeftW - 20, 1, EDGE);
        array<string> labels = {"НАГРУЗКА", "ЗДОРОВЬЕ", "ВЫНОСЛ.", "ВОДА", "СЫТОСТЬ"};
        for (int i = 0; i < labels.Count(); i++)
        {
            if (i > 0)
                Panel(m_Frame, x + width * i, y + 9, 1, 29, LINE);
            Label(m_Frame, labels[i], x + width * i + 5, y + 6, width - 7, 11, MUTED, true);
            m_Stats.Insert(Label(m_Frame, "", x + width * i + 5, y + 20, width - 7, 15, TEXT, true));
        }
        RefreshStats();
    }

    protected string Percent(float fraction)
    {
        return Math.Round(Math.Clamp(fraction, 0, 1) * 100).ToString() + "%";
    }

    protected void RefreshStats()
    {
        if (m_Stats.Count() != 5)
            return;
        float kg = Math.Round(m_Player.GetPlayerLoad() / 100) / 10.0;
        m_Stats[0].SetText(kg.ToString() + " кг");
        PIM_State state = m_Player.PIM_ClientState;
        if (!state)
            return;
        m_Stats[1].SetText(Percent(state.Health));
        m_Stats[2].SetText(Percent(m_Player.GetStaminaHandler().GetSyncedStaminaNormalized()));
        m_Stats[3].SetText(Percent(state.Water));
        m_Stats[4].SetText(Percent(state.Energy));
    }

    protected PIM_Panel CargoPanel(Widget layer, int kind, int slot, EntityAI owner, int cols, int rows, float x, float y, float cell, float yOffset = 0)
    {
        PIM_Panel panel = new PIM_Panel;
        panel.Kind = kind;
        panel.SlotId = slot;
        panel.Owner = owner;
        panel.Columns = cols;
        panel.Rows = rows;
        panel.Cell = cell;
        panel.Rect = new PIM_Rect(x, y + yOffset, cols * cell, rows * cell);
        m_Panels.Insert(panel);
        Panel(layer, x, y, cols * cell, rows * cell, GRID);
        for (int column = 0; column <= cols; column++)
            Panel(layer, x + column * cell, y, 1, rows * cell, LINE);
        for (int row = 0; row <= rows; row++)
            Panel(layer, x, y + row * cell, cols * cell, 1, LINE);
        return panel;
    }

    protected string EntryKey(PIM_Entry entry)
    {
        if (!g_Game.IsMultiplayer() && entry.ItemObject)
            return entry.ItemObject.ToString();
        return string.Format("%1:%2", entry.NetLow, entry.NetHigh);
    }

    protected bool IsSelected(PIM_Entry entry)
    {
        return m_Multi.Find(EntryKey(entry)) != -1;
    }

    protected void SelectEntry(PIM_Panel panel, PIM_Entry entry)
    {
        string key = EntryKey(entry);
        bool control = KeyState(KeyCode.KC_LCONTROL) || KeyState(KeyCode.KC_RCONTROL);
        bool shift = KeyState(KeyCode.KC_LSHIFT) || KeyState(KeyCode.KC_RSHIFT);
        int anchor = -1;
        if (shift)
        {
            foreach (PIM_Entry other : panel.Items)
            {
                if (EntryKey(other) == m_AnchorKey)
                    anchor = other.Row * 100 + other.Column;
            }
        }
        if (anchor >= 0)
        {
            if (!control)
                m_Multi.Clear();
            int last = entry.Row * 100 + entry.Column;
            foreach (PIM_Entry rangeItem : panel.Items)
            {
                int position = rangeItem.Row * 100 + rangeItem.Column;
                if (position >= Math.Min(anchor, last) && position <= Math.Max(anchor, last))
                    m_Multi.Insert(EntryKey(rangeItem));
            }
            return;
        }

        int index = m_Multi.Find(key);
        if (control)
        {
            if (index >= 0)
                m_Multi.Remove(index);
            else
                m_Multi.Insert(key);
        }
        else if (index < 0)
        {
            m_Multi.Clear();
            m_Multi.Insert(key);
        }
        m_AnchorKey = key;
    }

    protected EntityAI RenderItem(PIM_Entry entry)
    {
        if (entry.ItemObject)
            return entry.ItemObject;
        EntityAI proxy = m_Proxies.Get(entry.TypeName);
        if (!proxy)
        {
            proxy = EntityAI.Cast(g_Game.CreateObjectEx(entry.TypeName, "0 -1000 0", ECE_LOCAL | ECE_SETUP | ECE_KEEPHEIGHT | ECE_NOPERSISTENCY_WORLD | ECE_NOLIFETIME));
            if (proxy)
                m_Proxies.Set(entry.TypeName, proxy);
        }
        return proxy;
    }

    protected void Preview(ItemPreviewWidget image, EntityAI entity, bool flipped)
    {
        image.SetItem(entity);
        if (!entity)
            return;
        image.SetView(entity.GetViewIndex());
        image.SetForceFlipEnable(true);
        image.SetForceFlip(flipped);
        image.SetModelOrientation("0 0 0");
    }

    protected void DrawEntry(Widget layer, PIM_Panel target, PIM_Entry entry, float x, float y, float width, float height, float yOffset = 0)
    {
        target.Items.Insert(entry);
        target.ItemRects.Insert(new PIM_Rect(x, y + yOffset, width, height));
        Panel(layer, x + 1, y + 1, width - 1, height - 1, ITEM_FILL);
        Outline(layer, x + 1, y + 1, width - 1, height - 1, EDGE);

        EntityAI entity = RenderItem(entry);
        if (entity)
        {
            ItemPreviewWidget preview = ItemPreviewWidget.Cast(Make("item", layer));
            Place(preview, x + 3, y + 2, width - 6, height - 5);
            Preview(preview, entity, entry.Flipped && target.Kind != PIM_Endpoint.EQUIP);
        }
        else
            Label(layer, entry.Label, x + 3, y + 2, width - 6, 12, TEXT);

        if (entry.CountLabel != "")
            Label(layer, entry.CountLabel, x + 4, y + height - 17, width - 8, 13, TEXT, true);
        float bar = Math.Min(25, width * 0.39);
        Panel(layer, x + width - bar - 4, y + height - 5, bar, 2, EDGE);
        Panel(layer, x + width - bar - 4, y + height - 5, bar * entry.Condition, 2, OLIVE);
    }

    protected void DrawGridEntry(Widget layer, PIM_Panel panel, PIM_Entry entry, float yOffset = 0)
    {
        float cell = panel.Cell;
        DrawEntry(layer, panel, entry, panel.Rect.X + entry.Column * cell, panel.Rect.Y - yOffset + entry.Row * cell, entry.Columns(entry.Flipped) * cell, entry.Rows(entry.Flipped) * cell, yOffset);
    }

    protected void DrawEquipment()
    {
        m_Equipment = Make("layer", m_Frame);
        float gutter = 10;
        float slotWidth = Math.Min(90, (m_LeftW - 42) * 0.28);
        float firstRow = m_Top + 57;
        float rowHeight = Math.Min(82, (m_Bottom - firstRow - 145) / 5);
        for (int i = 0; i < m_SlotNames.Count(); i++)
        {
            int slot = InventorySlots.GetSlotIdFromString(m_SlotNames[i]);
            if (!InventorySlots.IsSlotIdValid(slot) || !m_Player.GetInventory().HasAttachmentSlot(slot))
                continue;

            float x = m_LeftX + gutter;
            float y = firstRow + i * rowHeight;
            float width = slotWidth;
            float height = rowHeight - 5;
            if (i >= 4 && i < 9)
            {
                x = m_LeftX + m_LeftW - slotWidth - gutter;
                y = firstRow + (i - 4) * rowHeight;
            }
            if (i == 9)
                y = firstRow + 4 * rowHeight;
            if (i >= 10)
            {
                width = (m_LeftW - gutter * 3) / 2;
                height = 78;
                y = m_Bottom - height - 52;
                x = m_LeftX + gutter + (i - 10) * (width + gutter);
            }

            Panel(m_Equipment, x, y, width, height, GRID);
            Outline(m_Equipment, x, y, width, height, LINE);
            Label(m_Equipment, m_SlotLabels[i], x + 5, y + 3, width - 10, 12, MUTED, true);
            PIM_Panel panel = new PIM_Panel;
            panel.Kind = PIM_Endpoint.EQUIP;
            panel.SlotId = slot;
            panel.Rect = new PIM_Rect(x, y, width, height);
            m_Panels.Insert(panel);

            EntityAI equipped = m_Player.GetInventory().FindAttachment(slot);
            if (equipped && equipped != m_DepositReplica)
            {
                PIM_Entry entry = new PIM_Entry;
                entry.Capture(equipped);
                DrawEntry(m_Equipment, panel, entry, x + 3, y + 17, width - 6, height - 20);
            }
            else
                Panel(m_Equipment, x + width / 2 - 4, y + height / 2 + 5, 8, 1, EDGE);
        }
    }

    protected void Section(string title, float y)
    {
        Label(m_MidContent, title, 13, y, m_MidW - 26, 19, TEXT, true);
        Panel(m_MidContent, 13, y + 23, m_MidW - 26, 1, LINE);
    }

    protected float DrawCargo(EntityAI owner, int slot, float y, string caption)
    {
        CargoBase cargo;
        if (owner)
            cargo = owner.GetInventory().GetCargo();
        if (!cargo)
        {
            Label(m_MidContent, "Недоступно", 13, y + 2, m_MidW - 26, 17, MUTED);
            return y + 27;
        }
        if (caption != "")
        {
            Label(m_MidContent, caption, 13, y, m_MidW - 65, 15, MUTED);
            y += 18;
        }
        int cols = cargo.GetWidth();
        int rows = cargo.GetHeight();
        float cell = Math.Min(m_InventoryCell, (m_MidW - 28) / cols);
        PIM_Panel panel = CargoPanel(m_MidContent, PIM_Endpoint.CARGO, slot, owner, cols, rows, 13, y, cell, m_MidTop);
        panel.Rect.X += m_MidX;
        panel.CargoIndex = cargo.GetOwnerCargoIndex();
        for (int i = 0; i < cargo.GetItemCount(); i++)
        {
            EntityAI item = cargo.GetItem(i);
            if (!item || item == m_DepositReplica)
                continue;
            PIM_Entry entry = new PIM_Entry;
            entry.Capture(item);
            cargo.GetItemRowCol(i, entry.Row, entry.Column);
            float itemX = 13 + entry.Column * cell;
            float itemY = y + entry.Row * cell;
            DrawEntry(m_MidContent, panel, entry, itemX, itemY, entry.Columns(entry.Flipped) * cell, entry.Rows(entry.Flipped) * cell, m_MidTop);
            panel.ItemRects[panel.ItemRects.Count() - 1].X += m_MidX;
        }
        return y + rows * cell + 9;
    }

    protected void DrawInventory()
    {
        m_MidContent = Make("layer", m_MidViewport);
        Place(m_MidContent, 0, 0, m_W, m_H, m_MidW, m_MidHeight);
        m_MidContent.ClearFlags(WidgetFlags.CLIPCHILDREN);
        GameInventory inventory = m_Player.GetInventory();
        int pockets = InventorySlots.GetSlotIdFromString("PIM_Pockets");
        int vest = InventorySlots.GetSlotIdFromString("Vest");
        int back = InventorySlots.GetSlotIdFromString("Back");
        int pouch = InventorySlots.GetSlotIdFromString("PIM_Pouch");
        m_InventoryCell = 50;
        float y = 0 - m_Scroll;
        Section("КАРМАНЫ", y);
        y = DrawCargo(inventory.FindAttachment(pockets), pockets, y + 30, "");
        Section("РАЗГРУЗКА", y + 4);
        y = DrawCargo(inventory.FindAttachment(vest), vest, y + 34, "");
        Section("РЮКЗАК", y + 4);
        y = DrawCargo(inventory.FindAttachment(back), back, y + 34, "");
        Section("ПОДСУМОК", y + 4);
        y = DrawCargo(inventory.FindAttachment(pouch), pouch, y + 34, "");
        m_MaxScroll = Math.Max(0, y + m_Scroll - m_MidHeight + 4);
        if (m_MaxScroll > 0)
        {
            float thumb = Math.Max(22, m_MidHeight * m_MidHeight / (m_MidHeight + m_MaxScroll));
            float offset = Math.Clamp(m_Scroll / m_MaxScroll, 0, 1) * (m_MidHeight - thumb);
            Panel(m_MidContent, m_MidW - 7, 0, 2, m_MidHeight, LINE);
            Panel(m_MidContent, m_MidW - 7, offset, 2, thumb, OLIVE);
        }
    }

    protected string RefreshNearby()
    {
        m_Nearby.Clear();
        VicinityItemManager vicinity = VicinityItemManager.GetInstance();
        string stamp;
        foreach (EntityAI item : vicinity.GetVicinityItems())
        {
            if (!ItemBase.Cast(item) || !item.IsInventoryVisible() || item.DisableVicinityIcon() || item.GetHierarchyParent())
                continue;
            if (m_Player.GetInventory().IsPlaceholderEntity(item))
                continue;
            PIM_Entry entry = new PIM_Entry;
            entry.Capture(item);
            m_Nearby.Insert(item);
            stamp += string.Format("%1/%2;", item, entry.Stamp());
        }
        return stamp;
    }

    protected void DrawNearby()
    {
        float x = m_RightX + 13;
        float y = m_Top + 58;
        float width = m_RightW - 26;
        float height = m_DropRect.Y - y - 10;
        int columns = Math.Max(1, Math.Floor(width / 82));
        int rows = Math.Max(1, Math.Floor(height / 82));
        int totalRows = Math.Ceil(m_Nearby.Count() / (columns * 1.0));
        m_MaxNearbyRow = Math.Max(0, totalRows - rows);
        m_NearbyRow = Math.Clamp(m_NearbyRow, 0, m_MaxNearbyRow);
        PIM_Panel panel = new PIM_Panel;
        panel.Kind = NEARBY;
        panel.Rect = new PIM_Rect(x, y, width, height);
        m_Panels.Insert(panel);
        Panel(m_Stash, x, y, width, height, GRID);
        Outline(m_Stash, x, y, width, height, LINE);
        if (!m_Nearby.Count())
        {
            Label(m_Stash, "Поблизости нет предметов", x + 12, y + 10, width - 24, 21, MUTED);
            return;
        }

        float cell = (width - 11) / columns;
        int first = m_NearbyRow * columns;
        int visible = Math.Min(rows * columns, m_Nearby.Count() - first);
        for (int i = 0; i < visible; i++)
        {
            EntityAI item = m_Nearby[first + i];
            if (!item)
                continue;
            PIM_Entry entry = new PIM_Entry;
            entry.Capture(item);
            entry.Column = i % columns;
            entry.Row = i / columns;
            DrawEntry(m_Stash, panel, entry, x + 3 + entry.Column * cell, y + 3 + entry.Row * 82, cell - 4, 76);
        }
        if (m_MaxNearbyRow)
        {
            float thumb = height * rows / totalRows;
            float offset = (height - thumb) * m_NearbyRow / m_MaxNearbyRow;
            Panel(m_Stash, x + width - 5, y + offset, 2, thumb, OLIVE);
        }
    }

    protected void DrawRight()
    {
        m_Stash = Make("layer", m_Frame);
        if (!m_StashAvailable)
        {
            m_RightHeading.SetText("ПОБЛИЗОСТИ");
            DrawNearby();
            return;
        }

        m_RightHeading.SetText("ЛИЧНЫЙ СХРОН");
        PIM_State state = m_Player.PIM_ClientState;
        float y = m_Top + 58;
        float cell = Math.Min((m_RightW - 28) / state.Width, (m_Bottom - y - 44) / state.Height);
        float x = m_RightX + (m_RightW - state.Width * cell) / 2;
        PIM_Panel panel = CargoPanel(m_Stash, PIM_Endpoint.STASH, -1, null, state.Width, state.Height, x, y, cell);
        foreach (PIM_Entry entry : state.Items)
            DrawGridEntry(m_Stash, panel, entry);
    }

    protected void Rebuild()
    {
        if (m_Equipment)
            m_Equipment.Unlink();
        if (m_MidContent)
            m_MidContent.Unlink();
        if (m_Stash)
            m_Stash.Unlink();
        if (m_Overlay)
            m_Overlay.Unlink();
        m_Panels.Clear();
        m_Highlight.Clear();
        DrawEquipment();
        DrawInventory();
        DrawRight();
        m_Overlay = Make("layer", m_Frame);
        for (int i = 0; i < 5; i++)
            m_Highlight.Insert(Panel(m_Overlay, 0, 0, 1, 1, AMBER));
        m_Ghost = ItemPreviewWidget.Cast(Make("item", m_Overlay));
        m_SelectionOutline = null;
        HideDragWidgets();
        UpdateSelection();
        m_Preview.Refresh();
        m_Preview.UpdateItemInHands(m_Player.GetEntityInHands());
        m_PlayerStamp = PlayerStamp();
        m_StashStamp = StashStamp();
        m_DrawnNearbyStamp = m_NearbyStamp;
    }

    protected string PlayerStamp()
    {
        string stamp;
        GameInventory inventory = m_Player.GetInventory();
        for (int i = 0; i < inventory.AttachmentCount(); i++)
        {
            EntityAI equipped = inventory.GetAttachmentFromIndex(i);
            if (!equipped)
                continue;
            InventoryLocation location = new InventoryLocation;
            if (!equipped.GetInventory().GetCurrentInventoryLocation(location))
                continue;
            PIM_Entry equipment = new PIM_Entry;
            equipment.Capture(equipped);
            stamp += string.Format("%1/%2/%3;", equipped, location.GetSlot(), equipment.Stamp());

            CargoBase cargo = equipped.GetInventory().GetCargo();
            if (!cargo)
                continue;
            for (int j = 0; j < cargo.GetItemCount(); j++)
            {
                EntityAI item = cargo.GetItem(j);
                if (!item)
                    continue;
                PIM_Entry entry = new PIM_Entry;
                entry.Capture(item);
                cargo.GetItemRowCol(j, entry.Row, entry.Column);
                stamp += string.Format("%1/%2;", item, entry.Stamp());
            }
        }
        return stamp;
    }

    protected string StashStamp()
    {
        if (m_Player.PIM_ClientState)
            return m_Player.PIM_ClientState.Stamp();
        return "";
    }

    protected PIM_Panel HitPanel(float x, float y)
    {
        foreach (PIM_Panel panel : m_Panels)
        {
            if (panel.Kind == PIM_Endpoint.CARGO && (y < m_MidTop || y >= m_MidTop + m_MidHeight))
                continue;
            if (panel.Rect.Contains(x, y))
                return panel;
        }
        return null;
    }

    protected PIM_Entry HitItem(PIM_Panel panel, float x, float y)
    {
        if (panel)
        {
            for (int i = 0; i < panel.ItemRects.Count(); i++)
            {
                if (panel.ItemRects[i].Contains(x, y))
                    return panel.Items[i];
            }
        }
        return null;
    }

    protected bool IsDragged(PIM_Entry entry)
    {
        if (!entry || !m_Dragged)
            return false;
        if (!g_Game.IsMultiplayer())
            return entry.ItemObject == m_Dragged.ItemObject;
        return entry.NetLow == m_Dragged.NetLow && entry.NetHigh == m_Dragged.NetHigh;
    }

    protected void HideDragWidgets()
    {
        foreach (Widget mark : m_Highlight)
            mark.Show(false);
        if (m_Ghost)
        {
            m_Ghost.SetItem(null);
            m_Ghost.Show(false);
        }
    }

    protected void CancelDrag()
    {
        m_Dragged = null;
        m_Origin = null;
        m_DragStarted = false;
        m_PointerHeld = false;
        m_TurnPreview = false;
        m_ReleaseQueued = false;
        HideDragWidgets();
    }

    protected bool Overlaps(PIM_Entry entry, int row, int col, int rows, int cols)
    {
        return entry.Column < col + cols && entry.Column + entry.Columns(entry.Flipped) > col && entry.Row < row + rows && entry.Row + entry.Rows(entry.Flipped) > row;
    }

    protected bool CanMerge(PIM_Entry receiver, EntityAI moving)
    {
        if (!receiver || IsDragged(receiver) || receiver.TypeName != m_Dragged.TypeName || !moving)
            return false;
        if (receiver.ItemObject && m_Dragged.ItemObject)
            return receiver.ItemObject.CanBeCombined(m_Dragged.ItemObject, true);

        ItemBase stack = ItemBase.Cast(RenderItem(receiver));
        if (!stack || !stack.HasQuantity() || stack.GetQuantityMax() <= 1 || receiver.CountLabel == "")
            return false;
        if (stack.IsLiquidContainer() || stack.IsFood())
            return receiver.CountLabel != "100%";
        return receiver.CountLabel.ToInt() < stack.GetQuantityMax();
    }

    protected bool Evaluate(PIM_Panel target, float x, float y, out PIM_Move command, out PIM_Rect mark)
    {
        if (!m_Dragged || !m_Origin || !target || target.Kind == NEARBY)
            return false;

        command = new PIM_Move;
        command.SourceKind = m_Origin.Kind;
        command.SourceLow = m_Dragged.NetLow;
        command.SourceHigh = m_Dragged.NetHigh;
        command.TargetKind = target.Kind;
        command.SlotId = target.SlotId;
        command.CargoIndex = target.CargoIndex;
        command.Flip = m_Flipped;
        EntityAI moving = RenderItem(m_Dragged);

        if (target.Kind == PIM_Endpoint.EQUIP)
        {
            mark = target.Rect;
            if (!moving || target.Items.Count() > 0)
                return false;
            InventoryLocation dest = new InventoryLocation;
            dest.SetAttachment(m_Player, moving, target.SlotId);
            return GameInventory.LocationCanAddEntity(dest);
        }

        int row = Math.Floor((y - target.Rect.Y) / target.Cell);
        int col = Math.Floor((x - target.Rect.X) / target.Cell);
        int rows = m_Dragged.Rows(m_Flipped);
        int cols = m_Dragged.Columns(m_Flipped);
        command.Row = row;
        command.Column = col;
        if (target.Owner)
            target.Owner.GetNetworkID(command.TargetLow, command.TargetHigh);

        PIM_Entry onItem = HitItem(target, x, y);
        if (CanMerge(onItem, moving))
        {
            command.Merge = true;
            mark = new PIM_Rect(target.Rect.X + onItem.Column * target.Cell, target.Rect.Y + onItem.Row * target.Cell, onItem.Columns(onItem.Flipped) * target.Cell, onItem.Rows(onItem.Flipped) * target.Cell);
            return true;
        }

        mark = new PIM_Rect(target.Rect.X + col * target.Cell, target.Rect.Y + row * target.Cell, Math.Min(cols, target.Columns - col) * target.Cell, Math.Min(rows, target.Rows - row) * target.Cell);
        if (col + cols > target.Columns || row + rows > target.Rows || target.Owner == moving)
            return false;

        foreach (PIM_Entry entry : target.Items)
        {
            if (!IsDragged(entry) && Overlaps(entry, row, col, rows, cols))
                return false;
        }

        if (target.Kind == PIM_Endpoint.CARGO && moving && !moving.CanPutInCargo(target.Owner))
            return false;
        return true;
    }

    protected void Mark(PIM_Rect rect, int color)
    {
        if (!rect)
            return;
        Place(m_Highlight[0], rect.X, rect.Y, rect.W, rect.H);
        Place(m_Highlight[1], rect.X, rect.Y, rect.W, 2);
        Place(m_Highlight[2], rect.X, rect.Y + rect.H - 2, rect.W, 2);
        Place(m_Highlight[3], rect.X, rect.Y, 2, rect.H);
        Place(m_Highlight[4], rect.X + rect.W - 2, rect.Y, 2, rect.H);
        foreach (Widget piece : m_Highlight)
        {
            piece.SetColor(color);
            piece.SetAlpha(1);
            piece.Show(true);
        }
        m_Highlight[0].SetAlpha(0.24);
    }

    protected void Message(string value, float seconds)
    {
        m_Message = value;
        m_MessageTimer = seconds;
    }

    protected void Cursor(out float x, out float y)
    {
        int mouseX;
        int mouseY;
        float screenX;
        float screenY;
        GetMousePos(mouseX, mouseY);
        layoutRoot.GetScreenPos(screenX, screenY);
        x = (mouseX - screenX) / m_Scale;
        y = (mouseY - screenY) / m_Scale;
    }

    bool PIM_PointerDown()
    {
        if (!m_CustomVisible || !m_Player || m_Pending || m_PointerHeld)
            return false;
        float x;
        float y;
        Cursor(x, y);
        m_Origin = HitPanel(x, y);
        m_Dragged = HitItem(m_Origin, x, y);
        if (!m_Dragged)
        {
            if (!m_Origin && x > m_LeftX + m_LeftW * 0.27 && x < m_LeftX + m_LeftW * 0.73 && y > m_Top + 50 && y < m_Bottom - 130)
            {
                m_TurnPreview = true;
                m_PointerHeld = true;
                m_TurnX = x;
                return true;
            }
            return false;
        }
        SelectEntry(m_Origin, m_Dragged);

        m_PointerHeld = true;
        m_DragStarted = false;
        m_PressX = x;
        m_PressY = y;
        m_Flipped = m_Dragged.Flipped;
        m_SelectedEntity = m_Dragged.ItemObject;
        m_ItemName.SetText(m_Dragged.Label);
        UpdateSelection();
        return true;
    }

    bool PIM_PointerUp()
    {
        if (!m_CustomVisible || !m_PointerHeld)
            return false;
        m_ReleaseQueued = true;
        return true;
    }

    protected void FinishPointer()
    {
        if (m_TurnPreview)
        {
            CancelDrag();
            return;
        }
        if (!m_PointerHeld || !m_Dragged)
            return;

        float x;
        float y;
        Cursor(x, y);
        PIM_Panel target = HitPanel(x, y);
        if (m_DragStarted || Math.AbsFloat(x - m_PressX) > 4 || Math.AbsFloat(y - m_PressY) > 4)
        {
            PIM_Move command;
            PIM_Rect mark;
            if (m_DropRect.Contains(x, y) || (target && target.Kind == NEARBY && m_Origin.Kind != NEARBY))
                DropItem(m_Dragged.ItemObject);
            else if (Evaluate(target, x, y, command, mark))
            {
                SendMove(command, m_Dragged.ItemObject);
            }
            else if (target)
                Message("Перемещение невозможно", 2);
        }
        else
        {
            int now = g_Game.GetTime();
            string key = EntryKey(m_Dragged);
            if (key == m_LastClickKey && now - m_LastClick < 350)
            {
                m_LastClickKey = "";
                m_QuickQueue.Clear();
                foreach (string selected : m_Multi)
                    m_QuickQueue.Insert(selected);
                if (m_QuickQueue.Count() == 0)
                    m_QuickQueue.Insert(key);
            }
            else
            {
                m_LastClick = now;
                m_LastClickKey = key;
            }
        }
        CancelDrag();
    }

    protected void SendMove(PIM_Move command, EntityAI item)
    {
        if (command.SourceKind == NEARBY)
        {
            if (!TakeNearby(command, item))
                Message("Перемещение невозможно", 2);
            m_RefreshIn = 0;
            return;
        }

        command.Request = ++m_NextRequest;
        m_Pending = command.Request;
        m_InFlight = command;
        m_MoveSource = item;
        m_Await = 5;
        Message("Проверка перемещения…", 5);
        m_Player.PIM_Request(command, item);
    }

    protected bool TakeNearby(PIM_Move move, EntityAI item)
    {
        if (m_StashAvailable || !item || m_Nearby.Find(item) == -1 || !m_Player.CanManipulateInventory())
            return false;
        InventoryLocation src = new InventoryLocation;
        if (!item.GetInventory().GetCurrentInventoryLocation(src) || src.GetType() != InventoryLocationType.GROUND)
            return false;
        InventoryLocation dst = new InventoryLocation;
        if (move.TargetKind == PIM_Endpoint.EQUIP)
            dst.SetAttachment(m_Player, item, move.SlotId);
        else if (move.TargetKind == PIM_Endpoint.CARGO)
        {
            EntityAI owner = m_Player.GetInventory().FindAttachment(move.SlotId);
            if (!owner)
                return false;
            if (g_Game.IsMultiplayer() && !PIM_Service.SameNet(owner, move.TargetLow, move.TargetHigh))
                return false;
            CargoBase cargo = owner.GetInventory().GetCargo();
            if (!cargo || cargo.GetOwnerCargoIndex() != move.CargoIndex)
                return false;
            if (move.Merge)
            {
                ItemBase stack = ItemBase.Cast(PIM_Service.ItemAt(cargo, move.Row, move.Column, item));
                if (!stack || !stack.CanBeCombined(item, true) || !GameInventory.CheckManipulatedObjectsDistances(item, m_Player, 3.0))
                    return false;
                stack.CombineItemsClient(ItemBase.Cast(item), true);
                return true;
            }
            dst.SetCargoAuto(cargo, item, move.Row, move.Column, move.Flip);
        }
        else
            return false;
        return GameInventory.LocationCanAddEntity(dst) && m_Player.PredictiveTakeToDst(src, dst);
    }

    protected void QuickMoveNext()
    {
        if (m_Pending || m_PointerHeld || !m_QuickQueue.Count())
            return;
        string key = m_QuickQueue[0];
        m_QuickQueue.RemoveOrdered(0);
        foreach (PIM_Panel source : m_Panels)
        {
            foreach (PIM_Entry entry : source.Items)
            {
                if (key != EntryKey(entry))
                    continue;

                bool pickUp = source.Kind == PIM_Endpoint.STASH || source.Kind == NEARBY;
                if (!pickUp && !m_StashAvailable)
                    return;
                m_Origin = source;
                m_Dragged = entry;
                foreach (PIM_Panel dest : m_Panels)
                {
                    if (pickUp && dest.Kind != PIM_Endpoint.CARGO)
                        continue;
                    if (!pickUp && dest.Kind != PIM_Endpoint.STASH)
                        continue;
                    for (int attempt = 0; attempt < 2; attempt++)
                    {
                        m_Flipped = entry.Flipped;
                        if (attempt)
                            m_Flipped = !m_Flipped;
                        for (int row = 0; row < dest.Rows; row++)
                        {
                            for (int col = 0; col < dest.Columns; col++)
                            {
                                PIM_Move command;
                                PIM_Rect mark;
                                if (Evaluate(dest, dest.Rect.X + (col + 0.5) * dest.Cell, dest.Rect.Y + (row + 0.5) * dest.Cell, command, mark))
                                {
                                    SendMove(command, entry.ItemObject);
                                    CancelDrag();
                                    return;
                                }
                            }
                        }
                    }
                }
                CancelDrag();
                Message("Нет места для предмета", 1.5);
                return;
            }
        }
    }

    protected void DropItem(EntityAI item)
    {
        if (item && m_Player.CanManipulateInventory() && m_Player.CanDropEntity(item) && item.GetHierarchyRootPlayer() == m_Player)
        {
            if (m_Player.PredictiveDropEntity(item))
                return;
        }
        Message("Этот предмет нельзя выбросить", 1.8);
    }

    protected void UpdateSelection()
    {
        if (m_SelectionOutline)
            m_SelectionOutline.Unlink();
        m_SelectionOutline = Make("layer", m_Overlay);
        foreach (PIM_Panel panel : m_Panels)
        {
            for (int index = 0; index < panel.Items.Count(); index++)
            {
                if (!IsSelected(panel.Items[index]))
                    continue;
                PIM_Rect rect = panel.ItemRects[index];
                if (panel.Kind == PIM_Endpoint.CARGO && (rect.Y < m_MidTop || rect.Y + rect.H > m_MidTop + m_MidHeight))
                    continue;
                Outline(m_SelectionOutline, rect.X + 1, rect.Y + 1, rect.W - 1, rect.H - 1, AMBER);
            }
        }
    }

    protected void UpdateDrag()
    {
        if (m_TurnPreview)
        {
            float turnX;
            float turnY;
            Cursor(turnX, turnY);
            m_PreviewYaw += (turnX - m_TurnX) * 0.7;
            m_TurnX = turnX;
            m_Preview.SetModelOrientation(Vector(0, m_PreviewYaw, 0));
            return;
        }
        if (!m_PointerHeld || !m_Dragged)
            return;

        float x;
        float y;
        Cursor(x, y);
        if (Math.AbsFloat(x - m_PressX) > 4 || Math.AbsFloat(y - m_PressY) > 4)
            m_DragStarted = true;
        if (!m_DragStarted)
            return;

        PIM_Move command;
        PIM_Rect mark;
        bool allowed;
        PIM_Panel target = HitPanel(x, y);
        if (m_DropRect.Contains(x, y) || (target && target.Kind == NEARBY && m_Origin.Kind != NEARBY))
        {
            mark = m_DropRect;
            if (target && target.Kind == NEARBY)
                mark = target.Rect;
            allowed = m_Dragged.ItemObject && m_Dragged.ItemObject.GetHierarchyRootPlayer() == m_Player && m_Player.CanDropEntity(m_Dragged.ItemObject);
        }
        else
            allowed = Evaluate(target, x, y, command, mark);
        foreach (Widget piece : m_Highlight)
            piece.Show(false);
        if (allowed)
            Mark(mark, AMBER);
        else
            Mark(mark, INVALID);
        float size = Math.Clamp(42 + 10 * m_Dragged.Columns(m_Flipped), 54, 100);
        Place(m_Ghost, x + 12, y + 12, size, size);
        EntityAI model = RenderItem(m_Dragged);
        if (m_Ghost.GetItem() != model)
            Preview(m_Ghost, model, m_Flipped);
        m_Ghost.Show(true);
    }
    override void Update(float timeslice)
    {
        if (!m_IsOpened || InventoryMenu.Cast(g_Game.GetUIManager().GetMenu()) != this)
            return;
        if (!m_Player)
            m_Player = PlayerBase.Cast(g_Game.GetPlayer());
        if (!m_Player)
        {
            super.Update(timeslice);
            return;
        }
        if (!m_CustomVisible)
            SetCustomVisible(true);
        bool accessible = m_Player.PIM_ClientState && m_Player.PIM_ClientState.Available;
        if (accessible != m_StashAvailable)
        {
            CancelDrag();
            m_Multi.Clear();
            m_QuickQueue.Clear();
            m_LastClickKey = "";
            m_AnchorKey = "";
            m_StashAvailable = accessible;
            m_RefreshIn = 0;
            Rebuild();
        }
        if (!m_StashAvailable)
            VicinityItemManager.GetInstance().Update(timeslice);
        if (!m_Player.IsAlive())
        {
            g_Game.GetMission().HideInventory();
            return;
        }

        m_QueryIn -= timeslice;
        m_RefreshIn -= timeslice;
        m_MessageTimer -= timeslice;
        m_Await -= timeslice;
        m_FastRefresh -= timeslice;
        if (m_Pending && m_Player.PIM_ClientReceipt && m_Player.PIM_ClientReceipt.Request == m_Pending)
        {
            int result = m_Player.PIM_ClientReceipt.Result;
            if (result == PIM_Protocol.MOVED)
            {
                if (m_InFlight && m_InFlight.TargetKind == PIM_Endpoint.STASH && !m_InFlight.Merge)
                    m_DepositReplica = m_MoveSource;
                else if (m_InFlight && m_InFlight.SourceKind == PIM_Endpoint.STASH)
                    m_DepositReplica = null;
                m_FastRefresh = 0.9;
                Message("Предмет перемещён", 1.4);
            }
            else if (result == PIM_Protocol.DENIED)
                Message("Схрон недоступен", 2);
            else
                Message("Перемещение отклонено", 2);
            m_Pending = 0;
            m_InFlight = null;
            m_MoveSource = null;
            if (m_CustomVisible && !m_PointerHeld)
                Rebuild();
            m_RefreshIn = 0;
        }
        if (m_Pending && m_Await <= 0)
        {
            m_Pending = 0;
            Message("Сервер не ответил", 2);
        }
        if (m_QueryIn <= 0 && !m_Pending)
        {
            m_Player.PIM_Query();
            m_QueryIn = 0.95;
        }

        if (!m_CustomVisible)
            return;

        if (m_RefreshIn <= 0 && !m_PointerHeld)
        {
            RefreshStats();
            if (!m_StashAvailable)
                m_NearbyStamp = RefreshNearby();
            m_RefreshIn = 0.19;
            if (m_FastRefresh > 0)
                m_RefreshIn = 0.05;
            float width;
            float height;
            layoutRoot.GetScreenSize(width, height);
            if (width != m_ScreenW || height != m_ScreenH)
            {
                CancelDrag();
                BuildFrame();
                Rebuild();
            }
            else if (m_PlayerStamp != PlayerStamp() || m_StashStamp != StashStamp() || (!m_StashAvailable && m_NearbyStamp != m_DrawnNearbyStamp))
            {
                Rebuild();
                if (m_Scroll > m_MaxScroll)
                {
                    m_Scroll = m_MaxScroll;
                    Rebuild();
                }
            }
        }

        if (m_MessageTimer > 0)
            m_HeaderState.SetText(m_Message);
        else if (m_Player.PIM_ClientState && m_Player.PIM_ClientState.Available)
            m_HeaderState.SetText("СХРОН ДОСТУПЕН");
        else
            m_HeaderState.SetText("");
        bool down = (GetMouseState(MouseState.LEFT) & 0x80000000) != 0;
        if (down && !m_MouseDown && !m_PointerHeld)
            PIM_PointerDown();
        if (!down && m_MouseDown && m_PointerHeld)
            PIM_PointerUp();
        m_MouseDown = down;
        bool rotateKey = KeyState(KeyCode.KC_R) != 0 || KeyState(KeyCode.KC_SPACE) != 0;
        bool rotateInput = GetUApi().GetInputByID(UAUIRotateInventory).LocalPress();
        if ((rotateKey && !m_RotateKey) || (rotateInput && !m_RotateInput && !m_RotateKey))
            RotateDragged();
        m_RotateKey = rotateKey;
        m_RotateInput = rotateInput;
        bool dropKey = KeyState(KeyCode.KC_DELETE) != 0;
        if (dropKey && !m_DropKey && !m_PointerHeld && !m_Pending && m_SelectedEntity)
            DropItem(m_SelectedEntity);
        m_DropKey = dropKey;
        if (!m_Pending && m_FastRefresh < 0.83)
            QuickMoveNext();
        if (m_ReleaseQueued)
            FinishPointer();
        else
            UpdateDrag();
    }

    protected void SetHudSuppressed(bool suppressed)
    {
        if (m_HudSuppressed == suppressed || !g_Game.GetMission() || !g_Game.GetMission().GetHud())
            return;
        m_HudSuppressed = suppressed;
        g_Game.GetMission().GetHud().ShowHudUI(!suppressed);
        g_Game.GetMission().GetHud().ShowQuickbarPlayer(!suppressed);
        g_Game.GetMission().GetHud().ShowHudInventory(!suppressed);
    }

    override bool OnMouseButtonDown(Widget w, int x, int y, int button)
    {
        if (button == MouseState.LEFT && PIM_PointerDown())
            return true;
        return super.OnMouseButtonDown(w, x, y, button);
    }

    override bool OnMouseButtonUp(Widget w, int x, int y, int button)
    {
        if (button == MouseState.LEFT && PIM_PointerUp())
            return true;
        return super.OnMouseButtonUp(w, x, y, button);
    }

    bool PIM_Scroll(int wheel)
    {
        if (!m_CustomVisible || !m_Player || m_PointerHeld)
            return false;
        float localX;
        float localY;
        Cursor(localX, localY);
        if (!m_StashAvailable && m_MaxNearbyRow && localX >= m_RightX && localX < m_RightX + m_RightW && localY >= m_Top + 58 && localY < m_DropRect.Y)
        {
            m_NearbyRow = Math.Clamp(m_NearbyRow - wheel, 0, m_MaxNearbyRow);
            Rebuild();
            return true;
        }
        if (localX < m_MidX || localX >= m_MidX + m_MidW || localY < m_MidTop || localY >= m_Bottom || !m_MaxScroll)
            return false;
        m_Scroll = Math.Clamp(m_Scroll - wheel * 48, 0, m_MaxScroll);
        Rebuild();
        return true;
    }

    bool RotateDragged()
    {
        if (!m_Dragged)
            return false;
        if (m_Dragged.Width != m_Dragged.Height)
        {
            m_Flipped = !m_Flipped;
            if (m_Ghost)
                Preview(m_Ghost, RenderItem(m_Dragged), m_Flipped);
        }
        return true;
    }

    override bool OnKeyDown(Widget w, int x, int y, int key)
    {
        if (m_CustomVisible && m_PointerHeld && (key == KeyCode.KC_R || key == KeyCode.KC_SPACE))
        {
            if (!m_RotateKey)
                RotateDragged();
            m_RotateKey = true;
            return true;
        }
        return super.OnKeyDown(w, x, y, key);
    }
}

class PIM_MenuInput extends ScriptedWidgetEventHandler
{
    InventoryMenu Menu;

    override bool OnMouseButtonDown(Widget w, int x, int y, int button)
    {
        if (!Menu)
            return false;
        if (button == MouseState.RIGHT)
            return Menu.RotateDragged();
        return button == MouseState.LEFT && Menu.PIM_PointerDown();
    }

    override bool OnMouseButtonUp(Widget w, int x, int y, int button)
    {
        return Menu && button == MouseState.LEFT && Menu.PIM_PointerUp();
    }

    override bool OnMouseWheel(Widget w, int x, int y, int wheel)
    {
        return Menu && Menu.PIM_Scroll(wheel);
    }
}

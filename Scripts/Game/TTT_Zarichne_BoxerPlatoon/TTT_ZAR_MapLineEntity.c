//! How a map line is drawn, after APP-6
enum TTT_ZAR_EMapLineType
{
	PLAIN,					//!< Line with the label at both ends
	BOUNDARY,				//!< Gap in the middle of every segment with the label in it, e.g. the echelon
	PHASE_LINE,				//!< "PL" and the label at both ends
	BATTLE_HANDOVER_LINE,	//!< "BHL" and the label at both ends
	LIMIT_OF_ADVANCE,		//!< "LOA" and the label at both ends
}

//! A line drawn on the map, such as a boundary, a battle handover line or a limit of advance.
//! Place one per line in the world and fill in its points. Every machine draws the lines of its own world, so nothing is replicated.
[EntityEditorProps(category: "TTT/Map", description: "Line drawn on the map, e.g. a boundary or phase line", color: "0 0 255 255")]
class TTT_ZAR_MapLineEntityClass : GenericEntityClass
{
}

class TTT_ZAR_MapLineEntity : GenericEntity
{
	[Attribute(desc: "Points of the line in world coordinates. Only X and Z are used", category: "Map line")]
	protected ref array<vector> m_aPoints;

	[Attribute("0", UIWidgets.ComboBox, desc: "How the line is drawn. Boundary: label in a gap in every segment. Phase line, BHL, LOA: code and label at both ends", enums: ParamEnumArray.FromEnum(TTT_ZAR_EMapLineType), category: "Map line")]
	protected TTT_ZAR_EMapLineType m_eType;

	[Attribute("", desc: "Boundary: echelon and units, e.g. II. Phase line: its name. Plain: text at both ends. Empty for no text", category: "Map line")]
	protected string m_sLabel;

	[Attribute("0 0 0 1", UIWidgets.ColorPicker, category: "Map line")]
	protected ref Color m_Color;

	[Attribute("2.5", UIWidgets.Slider, desc: "Width in pixels at 1080p, without the dark outline", params: "1 10 0.5", category: "Map line")]
	protected float m_fWidth;

	//------------------------------------------------------------------------------------------------
	array<vector> GetPoints()
	{
		return m_aPoints;
	}

	//------------------------------------------------------------------------------------------------
	TTT_ZAR_EMapLineType GetLineType()
	{
		return m_eType;
	}

	//------------------------------------------------------------------------------------------------
	string GetLabel()
	{
		return m_sLabel;
	}

	//------------------------------------------------------------------------------------------------
	//! Text in the gap of each segment. Empty if the line has none
	string GetMiddleText()
	{
		if (m_eType != TTT_ZAR_EMapLineType.BOUNDARY)
			return string.Empty;

		return m_sLabel.Trim();
	}

	//------------------------------------------------------------------------------------------------
	//! Text at both ends, code first. Empty if the line has none
	string GetEndText()
	{
		string label = m_sLabel.Trim();
		string code;
		switch (m_eType)
		{
			case TTT_ZAR_EMapLineType.BOUNDARY:
				return string.Empty;
			case TTT_ZAR_EMapLineType.PHASE_LINE:
				code = "PL";
				break;
			case TTT_ZAR_EMapLineType.BATTLE_HANDOVER_LINE:
				code = "BHL";
				break;
			case TTT_ZAR_EMapLineType.LIMIT_OF_ADVANCE:
				code = "LOA";
				break;
		}

		if (code.IsEmpty())
			return label;

		if (label.IsEmpty())
			return code;

		return code + " " + label;
	}

	//------------------------------------------------------------------------------------------------
	Color GetColor()
	{
		return m_Color;
	}

	//------------------------------------------------------------------------------------------------
	float GetWidth()
	{
		return m_fWidth;
	}

	//------------------------------------------------------------------------------------------------
	override protected void EOnInit(IEntity owner)
	{
		TTT_ZAR_MapLines.Register(this);
	}

	//------------------------------------------------------------------------------------------------
	void TTT_ZAR_MapLineEntity(IEntitySource src, IEntity parent)
	{
		SetEventMask(EntityEvent.INIT);
	}

	//------------------------------------------------------------------------------------------------
	void ~TTT_ZAR_MapLineEntity()
	{
		TTT_ZAR_MapLines.Unregister(this);
	}

#ifdef WORKBENCH
	//------------------------------------------------------------------------------------------------
	//! Shows the line in the World Editor, 2 m above the ground.
	override void _WB_AfterWorldUpdate(float timeSlice)
	{
		if (!m_aPoints || m_aPoints.Count() < 2)
			return;

		BaseWorld world = GetWorld();
		int color = m_Color.PackToInt();
		vector segment[2];
		for (int i = 1, count = m_aPoints.Count(); i < count; i++)
		{
			vector from = m_aPoints[i - 1];
			vector to = m_aPoints[i];
			from[1] = world.GetSurfaceY(from[0], from[2]) + 2;
			to[1] = world.GetSurfaceY(to[0], to[2]) + 2;
			segment[0] = from;
			segment[1] = to;
			Shape.CreateLines(color, ShapeFlags.ONCE | ShapeFlags.NOZBUFFER, segment, 2);
		}
	}
#endif
}

//! Draws all TTT_ZAR_MapLineEntity lines on every map that is opened: the map menu, the map item and the deployment map.
class TTT_ZAR_MapLines
{
	protected static ref array<TTT_ZAR_MapLineEntity> s_aLines;
	protected static ref TTT_ZAR_MapLines s_Instance;

	protected SCR_MapEntity m_MapEntity;
	protected CanvasWidget m_wCanvas;
	protected ref array<ref CanvasWidgetCommand> m_aCommands = {};
	protected ref array<RichTextWidget> m_aLabels = {};

	protected static const int LABEL_SIZE = 18;

	//! Dark line under every line, as in Congos Tactical Graphics, so lines stand out on any map background
	protected static const int OUTLINE_COLOR = 0xE6000000;
	protected static const float OUTLINE_EXTRA_WIDTH = 2.5;

	//! A boundary segment needs this many pixels at 1080p besides its gap, or it is drawn without gap and label
	protected static const float GAP_MIN_REST = 10;

	//------------------------------------------------------------------------------------------------
	protected void CreateLabel(string text, Color color, Widget parent, float alignmentY)
	{
		WidgetFlags flags = WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS | WidgetFlags.BLEND;
		RichTextWidget label = RichTextWidget.Cast(GetGame().GetWorkspace().CreateWidget(WidgetType.RichTextWidgetTypeID, flags, color, 0, parent));
		if (!label)
			return;

		label.SetText(text);
		label.SetExactFontSize(LABEL_SIZE);
		FrameSlot.SetSizeToContent(label, true);
		FrameSlot.SetAlignment(label, 0.5, alignmentY);
		m_aLabels.Insert(label);
	}

	//------------------------------------------------------------------------------------------------
	//! Half the gap in a boundary segment for this text, in pixels at 1080p. Same rule as Congos Tactical Graphics
	protected static float GetHalfGap(string text)
	{
		return text.Length() * 5 + 10;
	}

	//------------------------------------------------------------------------------------------------
	//! Adds the dark outline and the line itself
	protected void AddLine(array<float> vertices, int color, float width, float scale)
	{
		LineDrawCommand outline = new LineDrawCommand();
		outline.m_iColor = OUTLINE_COLOR;
		outline.m_fWidth = width + OUTLINE_EXTRA_WIDTH * scale;
		outline.m_fOutlineWidth = 0;
		outline.m_Vertices = vertices;
		m_aCommands.Insert(outline);

		LineDrawCommand line = new LineDrawCommand();
		line.m_iColor = color;
		line.m_fWidth = width;
		line.m_fOutlineWidth = 0;
		line.m_Vertices = vertices;
		m_aCommands.Insert(line);
	}

	//------------------------------------------------------------------------------------------------
	protected void SetLabel(int index, float x, float y, bool visible)
	{
		if (!m_aLabels.IsIndexValid(index))
			return;

		RichTextWidget label = m_aLabels[index];
		label.SetVisible(visible);
		if (!visible)
			return;

		WorkspaceWidget workspace = GetGame().GetWorkspace();
		FrameSlot.SetPos(label, workspace.DPIUnscale(x), workspace.DPIUnscale(y));
	}

	//------------------------------------------------------------------------------------------------
	static void Register(notnull TTT_ZAR_MapLineEntity line)
	{
		if (!s_aLines)
			s_aLines = {};

		if (!s_Instance)
		{
			s_Instance = new TTT_ZAR_MapLines();
			SCR_MapEntity.GetOnMapOpen().Insert(s_Instance.OnMapOpen);
			SCR_MapEntity.GetOnMapClose().Insert(s_Instance.OnMapClose);
		}

		if (!s_aLines.Contains(line))
			s_aLines.Insert(line);
	}

	//------------------------------------------------------------------------------------------------
	static void Unregister(TTT_ZAR_MapLineEntity line)
	{
		if (!s_aLines)
			return;

		s_aLines.RemoveItem(line);
		if (!s_aLines.IsEmpty() || !s_Instance)
			return;

		s_Instance.OnMapClose(null);
		SCR_MapEntity.GetOnMapOpen().Remove(s_Instance.OnMapOpen);
		SCR_MapEntity.GetOnMapClose().Remove(s_Instance.OnMapClose);
		s_Instance = null;
	}

	//------------------------------------------------------------------------------------------------
	protected void OnMapOpen(MapConfiguration config)
	{
		OnMapClose(config);

		m_MapEntity = SCR_MapEntity.GetMapInstance();
		if (!m_MapEntity || !config || !config.RootWidgetRef)
			return;

		Widget frame = config.RootWidgetRef.FindAnyWidget(SCR_MapConstants.MAP_FRAME_NAME);
		if (!frame)
			frame = config.RootWidgetRef;

		WorkspaceWidget workspace = GetGame().GetWorkspace();
		WidgetFlags flags = WidgetFlags.VISIBLE | WidgetFlags.IGNORE_CURSOR | WidgetFlags.NOFOCUS | WidgetFlags.BLEND;
		m_wCanvas = CanvasWidget.Cast(workspace.CreateWidget(WidgetType.CanvasWidgetTypeID, flags, Color.FromInt(Color.WHITE), 0, frame));
		if (!m_wCanvas)
			return;

		FrameSlot.SetAnchorMin(m_wCanvas, 0, 0);
		FrameSlot.SetAnchorMax(m_wCanvas, 1, 1);
		FrameSlot.SetOffsets(m_wCanvas, 0, 0, 0, 0);
		m_wCanvas.SetDrawCommands(m_aCommands);

		// Labels are created in the order Draw() walks through them: per line, first the gap labels, then the two end labels
		foreach (TTT_ZAR_MapLineEntity line : s_aLines)
		{
			if (!line || !line.GetPoints() || line.GetPoints().Count() < 2)
				continue;

			string middleText = line.GetMiddleText();
			if (!middleText.IsEmpty())
			{
				for (int i = 1, count = line.GetPoints().Count(); i < count; i++)
				{
					CreateLabel(middleText, line.GetColor(), frame, 0.5);
				}
			}

			string endText = line.GetEndText();
			if (!endText.IsEmpty())
			{
				CreateLabel(endText, line.GetColor(), frame, 1.1);
				CreateLabel(endText, line.GetColor(), frame, 1.1);
			}
		}

		Draw();
		GetGame().GetCallqueue().CallLater(Draw, 0, true);
	}

	//------------------------------------------------------------------------------------------------
	protected void OnMapClose(MapConfiguration config)
	{
		GetGame().GetCallqueue().Remove(Draw);
		m_aCommands.Clear();

		foreach (RichTextWidget label : m_aLabels)
		{
			if (label)
				label.RemoveFromHierarchy();
		}

		m_aLabels.Clear();
		if (m_wCanvas)
			m_wCanvas.RemoveFromHierarchy();

		m_wCanvas = null;
		m_MapEntity = null;
	}

	//------------------------------------------------------------------------------------------------
	//! Called every frame while a map is open, because the map moves when it is panned or zoomed.
	protected void Draw()
	{
		if (!m_wCanvas || !m_MapEntity || !m_MapEntity.IsOpen())
			return;

		WorkspaceWidget workspace = GetGame().GetWorkspace();
		m_aCommands.Clear();
		float scale = workspace.DPIScale(1000) / 1000.0; // DPIScale works in whole pixels, too coarse for 2.5 px lines
		int labelIndex;
		int x, y;

		foreach (TTT_ZAR_MapLineEntity line : s_aLines)
		{
			if (!line)
				continue;

			array<vector> points = line.GetPoints();
			if (!points || points.Count() < 2)
				continue;

			int color = line.GetColor().PackToInt();
			float width = line.GetWidth() * scale;

			array<float> screen = {};
			foreach (vector point : points)
			{
				m_MapEntity.WorldToScreen(point[0], point[2], x, y, true);
				screen.Insert(x);
				screen.Insert(y);
			}

			string middleText = line.GetMiddleText();
			if (middleText.IsEmpty())
			{
				AddLine(screen, color, width, scale);
			}
			else
			{
				// Boundary: every segment is broken in the middle, and the label sits in the gap
				float halfGap = GetHalfGap(middleText) * scale;
				float minLength = halfGap * 2 + GAP_MIN_REST * scale;
				for (int i = 2, count = screen.Count(); i < count; i += 2)
				{
					float fromX = screen[i - 2];
					float fromY = screen[i - 1];
					float toX = screen[i];
					float toY = screen[i + 1];
					float dx = toX - fromX;
					float dy = toY - fromY;
					float length = Math.Sqrt(dx * dx + dy * dy);
					float midX = (fromX + toX) * 0.5;
					float midY = (fromY + toY) * 0.5;

					if (length < minLength)
					{
						array<float> whole = {fromX, fromY, toX, toY};
						AddLine(whole, color, width, scale);
						SetLabel(labelIndex, 0, 0, false);
					}
					else
					{
						float gapX = dx / length * halfGap;
						float gapY = dy / length * halfGap;
						array<float> before = {fromX, fromY, midX - gapX, midY - gapY};
						array<float> after = {midX + gapX, midY + gapY, toX, toY};
						AddLine(before, color, width, scale);
						AddLine(after, color, width, scale);
						SetLabel(labelIndex, midX, midY, true);
					}

					labelIndex++;
				}
			}

			if (line.GetEndText().IsEmpty())
				continue;

			// first and last point, in the same order as the labels were created
			int last = screen.Count() - 2;
			SetLabel(labelIndex, screen[0], screen[1], true);
			SetLabel(labelIndex + 1, screen[last], screen[last + 1], true);
			labelIndex += 2;
		}

		m_wCanvas.SetDrawCommands(m_aCommands);
	}
}

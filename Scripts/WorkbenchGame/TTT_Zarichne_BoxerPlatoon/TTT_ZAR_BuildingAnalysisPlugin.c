#ifdef WORKBENCH
//! Measures the buildings in an area of the open world and writes their floors and wall openings to a text file.
//! Used to find buildings for strongholds and to place AI cover posts at their windows.
//! Lines: B id prefab x y z yaw height sizeX sizeZ floorY... and O id floor side x y z dirX dirZ width door
[WorkbenchPluginAttribute(name: "TTT: Analyse buildings", description: "Writes floors and wall openings of the buildings in an area to a text file", wbModules: {"WorldEditor"}, category: "TTT", awesomeFontCode: 0xF1AD)]
class TTT_ZAR_BuildingAnalysisPlugin : WorldEditorPlugin
{
	[Attribute("2450 0 600", desc: "South-west corner of the area, Y is ignored")]
	protected vector m_vAreaMin;

	[Attribute("3300 0 1750", desc: "North-east corner of the area, Y is ignored")]
	protected vector m_vAreaMax;

	protected static const string OUTPUT_FILE = "$profile:TTT_Buildings.txt";
	protected static const float EYE_HEIGHT = 1.4;
	protected static const float MIN_HEADROOM = 2.2;

	protected BaseWorld m_World;
	protected ref array<IEntity> m_aBuildings = {};

	//------------------------------------------------------------------------------------------------
	override void Configure()
	{
		Workbench.ScriptDialog("Analyse buildings", "Area to analyse", this);
	}

	//------------------------------------------------------------------------------------------------
	override void Run()
	{
		WorldEditorAPI api = ((WorldEditor)Workbench.GetModule(WorldEditor)).GetApi();
		if (!api || !api.GetWorld())
			return;

		m_World = api.GetWorld();
		m_aBuildings.Clear();
		vector min = m_vAreaMin;
		vector max = m_vAreaMax;
		min[1] = -200;
		max[1] = 1000;
		m_World.QueryEntitiesByAABB(min, max, AddBuilding);

		FileHandle file = FileIO.OpenFile(OUTPUT_FILE, FileMode.WRITE);
		if (!file)
		{
			Print("[TTT] Cannot write " + OUTPUT_FILE, LogLevel.ERROR);
			return;
		}

		foreach (int i, IEntity building : m_aBuildings)
		{
			Analyse(i, building, file);
		}

		file.Close();
		Print(string.Format("[TTT] %1 buildings written to %2", m_aBuildings.Count(), OUTPUT_FILE), LogLevel.NORMAL);
	}

	//------------------------------------------------------------------------------------------------
	protected bool AddBuilding(IEntity entity)
	{
		if (entity.GetParent() || !entity.GetPrefabData())
			return true;

		string prefab = entity.GetPrefabData().GetPrefabName();
		if (!prefab.Contains("Structures/") || prefab.Contains("Infrastructure") || prefab.Contains("Walls") || prefab.Contains("Fences") || prefab.Contains("Ruin"))
			return true;

		vector min, max;
		entity.GetBounds(min, max);
		if (max[1] - min[1] < 4 || (max[0] - min[0]) * (max[2] - min[2]) < 30)
			return true;

		m_aBuildings.Insert(entity);
		return true;
	}

	//------------------------------------------------------------------------------------------------
	//! \return fraction of the way from start to end at which something was hit, 1 if nothing
	protected float Trace(vector start, vector end, IEntity target = null)
	{
		TraceParam param = new TraceParam();
		param.Start = start;
		param.End = end;
		param.Include = target;
		param.Flags = TraceFlags.ENTS | TraceFlags.WORLD;
		param.LayerMask = EPhysicsLayerPresets.Projectile;
		return m_World.TraceMove(param, null);
	}

	//------------------------------------------------------------------------------------------------
	protected void Analyse(int id, IEntity building, FileHandle file)
	{
		vector min, max;
		building.GetBounds(min, max);

		// Floors: trace down through the building at 16 points and collect every surface that is hit
		array<float> hits = {};
		array<int> hitPoints = {};
		int point;
		for (int ix; ix < 4; ix++)
		{
			for (int iz; iz < 4; iz++)
			{
				float x = Math.Lerp(min[0] + 1, max[0] - 1, ix / 3.0);
				float z = Math.Lerp(min[2] + 1, max[2] - 1, iz / 3.0);
				float y = max[1] + 0.5;
				for (int n; n < 12 && y > min[1] - 1; n++)
				{
					vector from = building.CoordToParent(Vector(x, y, z));
					vector to = building.CoordToParent(Vector(x, min[1] - 1, z));
					float fraction = Trace(from, to);
					if (fraction >= 1)
						break;

					float hitY = y - fraction * (y - (min[1] - 1));
					hits.Insert(hitY);
					hitPoints.Insert(point);
					y = hitY - 0.3;
				}

				point++;
			}
		}

		// Group the surfaces into levels that most points share
		array<float> levels = {};
		array<float> sorted = {};
		sorted.Copy(hits);
		sorted.Sort();
		int first;
		while (first < sorted.Count())
		{
			int last = first;
			while (last + 1 < sorted.Count() && sorted[last + 1] - sorted[first] < 0.4)
			{
				last++;
			}

			if (last - first + 1 >= 5)
				levels.Insert(sorted[(first + last) / 2]);

			first = last + 1;
		}

		// Keep levels with headroom; the highest one is the roof
		array<float> floors = {};
		foreach (int i, float level : levels)
		{
			if (i == levels.Count() - 1 || levels[i + 1] - level >= MIN_HEADROOM)
				floors.Insert(level);
		}

		vector origin = building.GetOrigin();
		string line = string.Format("B %1 %2 %3 %4 %5 %6 %7 %8 %9", id, building.GetPrefabData().GetPrefabName(), origin[0], origin[1], origin[2], building.GetAngles()[1], max[1] - min[1], max[0] - min[0], max[2] - min[2]);
		foreach (float floor : floors)
		{
			line += " " + building.CoordToParent(Vector(0, floor, 0))[1].ToString(-1, 2);
		}

		file.WriteLine(line);

		// Openings: at eye height of each floor, march outward from the middle of the building through its
		// own walls only (glass and doors are separate entities and do not block); a line that leaves the
		// building without crossing the outer wall goes through a window or door
		foreach (int floorIndex, float floor : floors)
		{
			if (floorIndex == floors.Count() - 1 && floors.Count() > 1)
				continue; // roof

			if (floor < min[1] - 0.5 || floor < -1.5)
				continue; // not part of the building

			float eyeY = floor + EYE_HEIGHT;
			if (eyeY > max[1])
				continue;

			for (int side; side < 4; side++)
			{
				int axis = 0;
				int along = 2;
				float sign = 1;
				if (side == 1)
					sign = -1;
				else if (side == 2)
				{
					axis = 2;
					along = 0;
				}
				else if (side == 3)
				{
					axis = 2;
					along = 0;
					sign = -1;
				}

				float centre = (min[axis] + max[axis]) * 0.5;
				float bound = max[axis];
				if (sign < 0)
					bound = min[axis];

				// Last wall crossed by each line, measured outward from the centre; -1 when none
				array<float> samples = {};
				array<float> lastHits = {};
				for (float t = min[along] + 0.6; t <= max[along] - 0.6; t += 0.5)
				{
					samples.Insert(t);
					lastHits.Insert(LastWall(building, axis, along, sign, centre, bound, t, eyeY));
				}

				// The outer wall is where most lines end
				array<float> sortedHits = {};
				foreach (float hit : lastHits)
				{
					if (hit >= 0)
						sortedHits.Insert(hit);
				}

				if (sortedHits.Count() < 4)
					continue;

				sortedHits.Sort();
				float wallDistance = sortedHits[sortedHits.Count() * 3 / 4];

				int runStart = -1;
				for (int k; k <= samples.Count(); k++)
				{
					bool isOpen = false;
					if (k < samples.Count())
					{
						float lastHit = lastHits[k];
						isOpen = lastHit < 0 || lastHit < wallDistance - 0.8;
					}

					if (isOpen && runStart < 0)
						runStart = k;

					if (!isOpen && runStart >= 0)
					{
						int runEnd = k - 1;
						float width = (runEnd - runStart + 1) * 0.5;
						if (width >= 0.9 && width <= 4)
							WriteOpening(file, id, building, floorIndex, floor, axis, along, sign, centre + sign * (wallDistance - 0.8), (samples[runStart] + samples[runEnd]) * 0.5, width);

						runStart = -1;
					}
				}
			}
		}
	}

	//------------------------------------------------------------------------------------------------
	//! \return distance from the centre to the outermost wall of the building crossed by the line, -1 if none
	protected float LastWall(IEntity building, int axis, int along, float sign, float centre, float bound, float t, float y)
	{
		float last = -1;
		float distance = 0;
		float total = Math.AbsFloat(bound - centre) + 1.5;
		for (int n; n < 10; n++)
		{
			if (distance >= total)
				break;

			vector from, to;
			from[axis] = centre + sign * distance;
			to[axis] = centre + sign * total;
			from[along] = t;
			to[along] = t;
			from[1] = y;
			to[1] = y;
			float fraction = Trace(building.CoordToParent(from), building.CoordToParent(to), building);
			if (fraction >= 1)
				break;

			float hitDistance = distance + fraction * (total - distance);
			last = hitDistance;
			distance = hitDistance + 0.3;
		}

		return last;
	}

	//------------------------------------------------------------------------------------------------
	protected void WriteOpening(FileHandle file, int id, IEntity building, int floorIndex, float floor, int axis, int along, float sign, float standAt, float center, float width)
	{
		// Stand inside the window, on the floor found below that spot, under a ceiling
		vector local;
		local[axis] = standAt;
		local[along] = center;
		local[1] = floor + 1;
		vector top = building.CoordToParent(local);
		local[1] = floor - 0.6;
		vector bottom = building.CoordToParent(local);
		float fraction = Trace(top, bottom, building);
		if (fraction >= 1)
			return;

		vector position = top + (bottom - top) * fraction;
		local[1] = floor + 4;
		if (Trace(top, building.CoordToParent(local), building) >= 1)
			return; // no ceiling: outside

		// A door reaches down to the floor
		local[axis] = standAt + sign * 2;
		local[1] = floor + 0.4;
		vector lowPoint = local;
		local[axis] = standAt;
		string door = "0";
		if (Trace(building.CoordToParent(local), building.CoordToParent(lowPoint), building) >= 1)
			door = "1";

		vector direction;
		direction[axis] = sign;
		direction = building.VectorToParent(direction);
		file.WriteLine(string.Format("O %1 %2 %3 %4 %5 %6 %7 %8 %9", id, floorIndex, axis * 2 + (sign < 0), position[0], position[1], position[2], direction[0], direction[2], width) + " " + door);
	}
}
#endif

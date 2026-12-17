#ifdef WORKBENCH
//! Samples terrain heights on the grids listed in $profile:TTT_Sample.txt (lines: x0 z0 x1 z1 step)
//! and writes them to $profile:TTT_SampleHeights.txt (lines: x z y).
//! Used to find trench floors for AI posts.
[WorkbenchPluginAttribute(name: "TTT: Sample heights", description: "Writes terrain heights for the grids in TTT_Sample.txt", wbModules: {"WorldEditor"}, category: "TTT", awesomeFontCode: 0xF1DE)]
class TTT_ZAR_HeightSamplePlugin : WorldEditorPlugin
{
	protected static const string INPUT_FILE = "$profile:TTT_Sample.txt";
	protected static const string OUTPUT_FILE = "$profile:TTT_SampleHeights.txt";

	//------------------------------------------------------------------------------------------------
	override void Run()
	{
		WorldEditorAPI api = ((WorldEditor)Workbench.GetModule(WorldEditor)).GetApi();
		if (!api || !api.GetWorld())
			return;

		FileHandle input = FileIO.OpenFile(INPUT_FILE, FileMode.READ);
		if (!input)
		{
			Print("[TTT] Cannot read " + INPUT_FILE, LogLevel.ERROR);
			return;
		}

		FileHandle output = FileIO.OpenFile(OUTPUT_FILE, FileMode.WRITE);
		if (!output)
		{
			input.Close();
			Print("[TTT] Cannot write " + OUTPUT_FILE, LogLevel.ERROR);
			return;
		}

		int count;
		string line;
		while (input.ReadLine(line) >= 0)
		{
			array<string> parts = {};
			line.Split(" ", parts, true);
			if (parts.Count() < 5)
				continue;

			float x0 = parts[0].ToFloat();
			float z0 = parts[1].ToFloat();
			float x1 = parts[2].ToFloat();
			float z1 = parts[3].ToFloat();
			float step = parts[4].ToFloat();
			if (step <= 0)
				continue;

			for (float x = x0; x <= x1 + 0.001; x += step)
			{
				for (float z = z0; z <= z1 + 0.001; z += step)
				{
					output.WriteLine(string.Format("%1 %2 %3", x.ToString(-1, 2), z.ToString(-1, 2), api.GetTerrainSurfaceY(x, z).ToString(-1, 2)));
					count++;
				}
			}
		}

		input.Close();
		output.Close();
		Print(string.Format("[TTT] %1 heights written to %2", count, OUTPUT_FILE), LogLevel.NORMAL);
	}
}
#endif

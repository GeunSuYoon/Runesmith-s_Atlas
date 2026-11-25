#include "Data/DungeonLayout.h"

const FDungeonCell* FDungeonLayout::FindCell(const FIntPoint& Coord) const
{
	return (IsValid() && IsInside(Coord)) ? &Cells[ToIndex(Coord)] : nullptr;
}

FDungeonCell* FDungeonLayout::FindCell(const FIntPoint& Coord)
{
	return (IsValid() && IsInside(Coord)) ? &Cells[ToIndex(Coord)] : nullptr;
}

void FDungeonLayout::SetEdgeBoth(const FIntPoint& Coord, EDungeonDir Dir, EDungeonEdge Edge)
{
	if (FDungeonCell* Cell = FindCell(Coord))
	{
		Cell->Edges[(int32)Dir] = Edge;
	}
	if (FDungeonCell* Other = FindCell(Coord + DirOffset(Dir)))
	{
		Other->Edges[(int32)Opposite(Dir)] = Edge;
	}
}

FString FDungeonLayout::ToSignatureString() const
{
	FString Result = FString::Printf(TEXT("F%d|%s|%dx%d|E%d,%d|"), FloorIndex, *PresetRowName.ToString(), GridSize.X, GridSize.Y, EntranceCoord.X, EntranceCoord.Y);
	for (const FDungeonCell& Cell : Cells)
	{
		Result += FString::Printf(TEXT("%d:%d%d%d%d:%d:%s;"),
			(int32)Cell.Role,
			(int32)Cell.GetEdge(EDungeonDir::North), (int32)Cell.GetEdge(EDungeonDir::East),
			(int32)Cell.GetEdge(EDungeonDir::South), (int32)Cell.GetEdge(EDungeonDir::West),
			Cell.ModuleIndex, *Cell.MarkRowName.ToString());
	}
	return Result;
}

FString FDungeonLayout::ToAsciiString() const
{
	if (!IsValid())
	{
		return TEXT("(empty layout)");
	}

	// 북(+X)이 위, 동(+Y)이 오른쪽. 벽 '#', 통로 ' ', 금 간 벽 '%'
	const int32 Rows = GridSize.X * 2 + 1;
	const int32 Cols = GridSize.Y * 2 + 1;
	TArray<FString> Lines;
	Lines.Init(FString::ChrN(Cols, TEXT('#')), Rows);

	auto EdgeChar = [](EDungeonEdge Edge)
	{
		switch (Edge)
		{
		case EDungeonEdge::Passage:		return TEXT(' ');
		case EDungeonEdge::CrackedWall:	return TEXT('%');
		default:						return TEXT('#');
		}
	};

	for (const FDungeonCell& Cell : Cells)
	{
		const int32 Row = (GridSize.X - 1 - Cell.Coord.X) * 2 + 1;
		const int32 Col = Cell.Coord.Y * 2 + 1;

		TCHAR CellChar = TEXT(' ');
		switch (Cell.Role)
		{
		case EDungeonCellRole::Entrance:	CellChar = TEXT('E'); break;
		case EDungeonCellRole::Required:	CellChar = TEXT('R'); break;
		case EDungeonCellRole::Exit:		CellChar = TEXT('X'); break;
		case EDungeonCellRole::Chamber:		CellChar = TEXT('C'); break;
		case EDungeonCellRole::Corridor:	CellChar = TEXT('.'); break;
		default:							CellChar = TEXT(' '); break;
		}
		if (Cell.IsActive() && !Cell.MarkRowName.IsNone() && Cell.Role != EDungeonCellRole::Required)
		{
			CellChar = TEXT('M');
		}

		Lines[Row][Col] = CellChar;
		if (Cell.IsActive())
		{
			Lines[Row - 1][Col] = EdgeChar(Cell.GetEdge(EDungeonDir::North));
			Lines[Row + 1][Col] = EdgeChar(Cell.GetEdge(EDungeonDir::South));
			Lines[Row][Col + 1] = EdgeChar(Cell.GetEdge(EDungeonDir::East));
			Lines[Row][Col - 1] = EdgeChar(Cell.GetEdge(EDungeonDir::West));
		}
	}

	return FString::Join(Lines, TEXT("\n"));
}

FIntPoint FDungeonLayout::DirOffset(EDungeonDir Dir)
{
	switch (Dir)
	{
	case EDungeonDir::North:	return FIntPoint(1, 0);
	case EDungeonDir::East:		return FIntPoint(0, 1);
	case EDungeonDir::South:	return FIntPoint(-1, 0);
	default:					return FIntPoint(0, -1);
	}
}

EDungeonDir FDungeonLayout::Opposite(EDungeonDir Dir)
{
	return (EDungeonDir)(((int32)Dir + 2) % 4);
}

int32 FDungeonMapRecord::GetTotalVisitedCells() const
{
	int32 Total = 0;
	for (const FDungeonFloorRecord& Floor : Floors)
	{
		Total += Floor.VisitedCells.Num();
	}
	return Total;
}

int32 FDungeonMapRecord::GetTotalSurveyedMarks() const
{
	int32 Total = 0;
	for (const FDungeonFloorRecord& Floor : Floors)
	{
		Total += Floor.SurveyedMarks.Num();
	}
	return Total;
}

int32 FDungeonMapRecord::GetTotalOpenedWalls() const
{
	int32 Total = 0;
	TSet<FIntVector> Counted;
	for (const FDungeonFloorRecord& Floor : Floors)
	{
		Counted.Reset();
		for (const FDungeonEdgeKey& Edge : Floor.OpenedWalls)
		{
			// 경계 키는 (칸, 방향)이라 같은 벽을 이웃 칸 기준으로도 적을 수 있다. 남·서 변은 이웃 칸의 북·동 변으로 바꿔 센다.
			FIntPoint Coord = Edge.Coord;
			EDungeonDir Dir = Edge.Dir;
			if (Dir == EDungeonDir::South || Dir == EDungeonDir::West)
			{
				Coord += FDungeonLayout::DirOffset(Dir);
				Dir = FDungeonLayout::Opposite(Dir);
			}

			bool bAlreadyCounted = false;
			Counted.Add(FIntVector(Coord.X, Coord.Y, (int32)Dir), &bAlreadyCounted);
			if (!bAlreadyCounted)
			{
				++Total;
			}
		}
	}
	return Total;
}

#include "Delaunay3D.h"


Delaunay3D Delaunay3D::Tetrahedralize(const TArray<FVertex>& InVertices)
{
	Delaunay3D Delaunay = Delaunay3D();
	Delaunay.Vertices   = InVertices;
	Delaunay.PerformTetrahedralization();
	return Delaunay;
}

void Delaunay3D::PerformTetrahedralization()
{
	if (Vertices.Num() == 0) return;

	// Calculate bounding box.
	float MinX = Vertices[0].Position.X;
	float MinY = Vertices[0].Position.Y;
	float MinZ = Vertices[0].Position.Z;
	float MaxX = MinX;
	float MaxY = MinY;
	float MaxZ = MinZ;

	for (const FVertex Vertex : Vertices)
	{
		MinX = FMath::Min(MinX, Vertex.Position.X);
		MinY = FMath::Min(MinY, Vertex.Position.Y);
		MinZ = FMath::Min(MinZ, Vertex.Position.Z);
		MaxX = FMath::Max(MaxX, Vertex.Position.X);
		MaxY = FMath::Max(MaxY, Vertex.Position.Y);
		MaxZ = FMath::Max(MaxZ, Vertex.Position.Z);
	}

	float Dx       = MaxX - MinX;
	float Dy       = MaxY - MinY;
	float Dz       = MaxZ - MinZ;
	float DeltaMax = FMath::Max3(Dx, Dy, Dz) * 2.0f;

	// Create super tetrahedron.
	FVertex P1(FVector(MinX - 1.f, MinY - 1.f, MinZ - 1.f));
	FVertex P2(FVector(MaxX + DeltaMax, MinY - 1.f, MinZ - 1.f));
	FVertex P3(FVector(MinX - 1.f, MaxY + DeltaMax, MinZ - 1.f));
	FVertex P4(FVector(MinX - 1.f, MinY - 1.f, MaxZ + DeltaMax));

	Tetrahedrons.Add(FTetrahedron(P1, P2, P3, P4));

	// Perform triangulation for each vertex.
	for (const FVertex Vertex : Vertices)
	{
		TArray<FTriangle> TriangleBuffer;

		// Find tetrahedron whose circumsphere contains the vertex.
		for (FTetrahedron& Tet : Tetrahedrons)
		{
			if (Tet.CircumsphereContains(Vertex.Position))
			{
				Tet.IsBad = true;
				TriangleBuffer.Add(FTriangle(Tet.A, Tet.B, Tet.C));
				TriangleBuffer.Add(FTriangle(Tet.A, Tet.B, Tet.D));
				TriangleBuffer.Add(FTriangle(Tet.A, Tet.C, Tet.D));
				TriangleBuffer.Add(FTriangle(Tet.B, Tet.C, Tet.D));
			}
		}

		// Remove duplicate triangles(triangles that appear more than once).
		for (int32 i = 0; i < TriangleBuffer.Num(); ++i)
		{
			for (int32 j = i + 1; j < TriangleBuffer.Num(); ++j)
			{
				// if (FTriangle::AlmostEqual(TriangleBuffer[i], TriangleBuffer[j]))
				if (TriangleBuffer[i] == TriangleBuffer[j])
				{
					TriangleBuffer[i].IsBad = true;
					TriangleBuffer[j].IsBad = true;
				}
			}
		}

		// Remove 'bad' tetrahedrons and triangles.
		Tetrahedrons.RemoveAll([](const FTetrahedron& Tet) { return Tet.IsBad; });
		TriangleBuffer.RemoveAll([](const FTriangle& Tri) { return Tri.IsBad; });

		// Create new tetrahedron from the remaining triangles.
		for (const FTriangle& Tri : TriangleBuffer)
		{
			Tetrahedrons.Add(FTetrahedron(Tri.U, Tri.V, Tri.W, Vertex));
		}
	}

	// Remove tetrahedrons that include vertices from the super tetrahedron.
	Tetrahedrons.RemoveAll([P1, P2, P3, P4](const FTetrahedron& Tet)
	{
		return Tet.ContainsVertex(P1) || Tet.ContainsVertex(P2) ||
		       Tet.ContainsVertex(P3) || Tet.ContainsVertex(P4);
	});

	// Build triangle and edge sets (removing duplicates).
	TSet<FTriangle>     TriangleSet;
	TSet<FDelaunayEdge> EdgeSet;

	for (const FTetrahedron& Tet : Tetrahedrons)
	{
		const FTriangle ABC(Tet.A, Tet.B, Tet.C);
		const FTriangle ABD(Tet.A, Tet.B, Tet.D);
		const FTriangle ACD(Tet.A, Tet.C, Tet.D);
		const FTriangle BCD(Tet.B, Tet.C, Tet.D);

		if (!TriangleSet.Contains(ABC))
		{
			TriangleSet.Add(ABC);
			Triangles.Add(ABC);
		}
		if (!TriangleSet.Contains(ABD))
		{
			TriangleSet.Add(ABD);
			Triangles.Add(ABD);
		}
		if (!TriangleSet.Contains(ACD))
		{
			TriangleSet.Add(ACD);
			Triangles.Add(ACD);
		}
		if (!TriangleSet.Contains(BCD))
		{
			TriangleSet.Add(BCD);
			Triangles.Add(BCD);
		}

		const FDelaunayEdge AB(Tet.A, Tet.B);
		const FDelaunayEdge BC(Tet.B, Tet.C);
		const FDelaunayEdge CA(Tet.C, Tet.A);
		const FDelaunayEdge DA(Tet.D, Tet.A);
		const FDelaunayEdge DB(Tet.D, Tet.B);
		const FDelaunayEdge DC(Tet.D, Tet.C);

		if (!EdgeSet.Contains(AB))
		{
			EdgeSet.Add(AB);
			Edges.Add(AB);
		}
		if (!EdgeSet.Contains(BC))
		{
			EdgeSet.Add(BC);
			Edges.Add(BC);
		}
		if (!EdgeSet.Contains(CA))
		{
			EdgeSet.Add(CA);
			Edges.Add(CA);
		}
		if (!EdgeSet.Contains(DA))
		{
			EdgeSet.Add(DA);
			Edges.Add(DA);
		}
		if (!EdgeSet.Contains(DB))
		{
			EdgeSet.Add(DB);
			Edges.Add(DB);
		}
		if (!EdgeSet.Contains(DC))
		{
			EdgeSet.Add(DC);
			Edges.Add(DC);
		}
	}

	EnsureAllVerticesConnected();
}

void Delaunay3D::EnsureAllVerticesConnected()
{
	// Check if each input vertex is included in the final triangulation.
	TArray<FVertex> DisconnectedVertices;
	for (const FVertex& Vertex : Vertices)
	{
		if (!IsVertexIncluded(Vertex))
		{
			DisconnectedVertices.Add(Vertex);
		}
	}

	// Process disconnected vertices.
	for (const FVertex& Vertex : DisconnectedVertices)
	{
		ConnectOrphanVertex(Vertex);
	}
}

void Delaunay3D::ConnectOrphanVertex(const FVertex& Vertex)
{
	// Find the nearest existing vertex.
	float   MinDist = MAX_flt;
	FVertex NearestVertex;
	bool    FoundNearestVertex = false;

	for (const FDelaunayEdge& Edge : Edges)
	{
		float DistU = FVector::DistSquared(Vertex.Position, Edge.U.Position);
		if (DistU < MinDist)
		{
			MinDist            = DistU;
			NearestVertex      = Edge.U;
			FoundNearestVertex = true;
		}

		float DistV = FVector::DistSquared(Vertex.Position, Edge.V.Position);
		if (DistV < MinDist)
		{
			MinDist            = DistV;
			NearestVertex      = Edge.V;
			FoundNearestVertex = true;
		}
	}

	if (FoundNearestVertex)
	{
		Edges.Add(FDelaunayEdge(Vertex, NearestVertex));

		// Find two vertices connected to the nearest vertex to create a triangle.
		TArray<FVertex> ConnectedVertices;

		for (const FDelaunayEdge& Edge : Edges)
		{
			if (FVector::DistSquared(Edge.U.Position, NearestVertex.Position) < 0.001f)
			{
				ConnectedVertices.Add(Edge.V);
			}
			else if (FVector::DistSquared(Edge.V.Position, NearestVertex.Position) < 0.001f)
			{
				ConnectedVertices.Add(Edge.U);
			}

			if (ConnectedVertices.Num() >= 2) break;
		}

		// If two or more connected vertices are found, create triangles and a tetrahedron.
		if (ConnectedVertices.Num() >= 2)
		{
			Triangles.Add(FTriangle(Vertex, NearestVertex, ConnectedVertices[0]));
			Edges.Add(FDelaunayEdge(Vertex, ConnectedVertices[0]));

			Triangles.Add(FTriangle(Vertex, NearestVertex, ConnectedVertices[1]));
			Edges.Add(FDelaunayEdge(Vertex, ConnectedVertices[1]));

			Tetrahedrons.Add(FTetrahedron(Vertex, NearestVertex, ConnectedVertices[0], ConnectedVertices[1]));
		}
	}
}

bool Delaunay3D::IsVertexIncluded(const FVertex& Vertex) const
{
	constexpr float Epsilon = 0.001f;

	// Check all tetrahedrons to see if the vertex is included.
	for (const FTetrahedron& Tet : Tetrahedrons)
	{
		if (FVector::DistSquared(Vertex.Position, Tet.A.Position) < Epsilon ||
		    FVector::DistSquared(Vertex.Position, Tet.B.Position) < Epsilon ||
		    FVector::DistSquared(Vertex.Position, Tet.C.Position) < Epsilon ||
		    FVector::DistSquared(Vertex.Position, Tet.D.Position) < Epsilon)
		{
			return true;
		}
	}

	// Check edges.
	for (const FDelaunayEdge& Edge : Edges)
	{
		if (FVector::DistSquared(Vertex.Position, Edge.U.Position) < Epsilon ||
		    FVector::DistSquared(Vertex.Position, Edge.V.Position) < Epsilon)
		{
			return true;
		}
	}

	return false;
}

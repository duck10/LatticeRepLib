#ifndef DIRICHLET_H
#define DIRICHLET_H

#include "DirichletCellFaces.h"
#include "DirichletSettings.h"
#include "LatticeCell.h"
#include "LRL_Cell.h"
#include "LRL_Cell_Degrees.h"
#include "LRL_Vector3.h"
#include "TNear.h"

#include <map>
#include <vector>


typedef std::pair<double, Vector_3 > ANGLE_COORDS;
typedef std::vector< ANGLE_COORDS > ANGLELIST;
typedef std::vector<ANGLELIST> ANGLESFORFACES;

class DirichletCell {
public:
   friend std::ostream& operator<< (std::ostream&, const DirichletCell&);
   DirichletCell() = default;
   explicit DirichletCell(const LatticeCell& inputList,
      const DirichletSettings& settings = DirichletSettings());
   void ProcessInputCell(const LRL_Cell& reducedCell);

   std::string GetStrCell() const { return m_strCell; }
   LRL_Cell GetCell() const { return m_cell; }
   LRL_Cell GetReducedCell() const { return m_reducedCell; }
   const DirichletSettings& GetSettings() const { return m_settings; }
   std::vector<std::string> GetStrIndices() const { return m_strIndices; }
   std::vector<std::vector<int> > GetIndices() const { return m_indices; }
   std::vector<double> GetAreas() const { return m_areas; }
   Cell_Faces GetCellFaces() const { return m_cellFaces; }
   Matrix_3x3 GetCartesianMatrix() const { return m_cart; }
   ANGLESFORFACES GetAnglesForFaces() const { return m_facesWithVertices; }
   static double AreaOfOneFace(const ANGLELIST& face);
   static Vector_3 CenterOfMassForOneFace(const ANGLELIST& list);
   static Vector_3 RecoverIndicesOfOneFace(const Matrix_3x3& minv, const ANGLELIST& list);
   static std::vector<Vector_3> RecoverIndicesOfFaces(const Matrix_3x3& m_cart, const ANGLESFORFACES& newRinged);
   std::vector<std::vector<int> > ConvertAllVectorIndicesToInt(const std::vector<Vector_3>& v);
   std::vector<std::string> ConvertAllVectorIndicesToString(const std::vector<Vector_3>& vin);
   std::string ConvertVectorIndicesToString(const Vector_3& vin);
   std::vector<int> ConvertVectorIndicesToInt(const Vector_3& vin);
   std::vector<Vector_3> GetVertices() const { return m_vertices; }
   // the vertices as text lines (Cartesian, then fractional coordinates of
   // the reduced cell), for the VERTICES control
   std::vector<std::string> VerticesAsText() const;

private:
   std::string m_strCell;
   LRL_Cell m_cell;
   LRL_Cell m_reducedCell;
   std::vector<std::string> m_strIndices;
   std::vector<std::vector<int> > m_indices;
   std::vector<double> m_areas;
   Cell_Faces m_cellFaces;
   Matrix_3x3 m_cart;
   ANGLESFORFACES m_facesWithVertices;
   std::vector<Vector_3> m_vertices;
   DirichletSettings m_settings;
   //const CNearTree<Vector_3> tree = CreateTreeOfLatticePoints(cart);
   //std::vector<DirichletFace> dirichletFaces = Cell_Faces::CreateFaces(tree);
};

class DirichletSVG {
public:
   DirichletSVG(const DirichletCell& dc);
   std::string OutputSVG(const std::vector<std::string>& stereoImages,
      const std::string& extra) const;
private:
   const DirichletCell m_dirCell;
};

class Dirichlet {
public:
   static ANGLELIST RotateOneFace(const Matrix_3x3& m, const ANGLELIST& input);
   static ANGLESFORFACES RotateAllFaces(const Matrix_3x3& m, const ANGLESFORFACES& input);
   static ANGLESFORFACES RotateObject(const Matrix_3x3& m, const ANGLESFORFACES& ring);
   static ANGLESFORFACES Z_SortAllFaces(const ANGLESFORFACES& newRinged);
   static double CleanNearZero(const double d);
   static Vector_3 CleanNearZero(const Vector_3& v);
   static std::string CreateStereoSVGText(const DirichletCell& dc);
   static std::string DrawOneDirichletRing(const double scale, const ANGLELIST& ring,
      const std::string& faceColor);
   static std::string EdgeLengths(const ANGLELIST& list);
   static std::string FaceRecords(const ANGLESFORFACES& rings, const std::vector<Vector_3>& indices);
   static std::string HandleOneCell(const DirichletCell& dc);
   static std::string OneFaceRecord(const ANGLELIST& face, const Vector_3& index);
   static std::string OutputOneFace(const size_t index, const size_t vertices, const std::string& faceRecord);
   static std::vector<ANGLESFORFACES> CreateSeriesOfImages(const ANGLESFORFACES& inputRingsOfFace,
      const size_t nImages, const Matrix_3x3& initialRotation, const Matrix_3x3& rotationBetween);
   static std::vector<double> Z_Angles(const std::vector<Vector_3>& vcm);
   static std::vector<std::string> DrawDirichletRings(const ANGLESFORFACES& newRinged, const DirichletSettings& settings);
   static std::vector<std::string> DrawSeriesOfObjects(const std::vector<ANGLESFORFACES>& series,
      const DirichletSettings& settings);
   std::vector<std::string> GetUpwardSymmetry(const std::string& s) const;
   static std::vector<std::string> MadeStereo(const std::vector<std::string>& vsin, const int yposition);
   static std::vector<Vector_3> CentersOfMassForAllFaces(const ANGLESFORFACES& list);
   static std::vector<Vector_3> GetVerticesFromFaces(const ANGLESFORFACES& faces);
   static Vector_3 round(const Vector_3& vin);
   static void ListVertices(const DirichletCell& dc);
   static void PrintOneFaceRecord(const ANGLELIST& face, const Vector_3& index);

private:
};

#endif  // DIRICHLET

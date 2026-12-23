CXXFLAGS	?=	-O3 -std=gnu++20
COMMAND = CmdSpectral

HEADERS = CmdSpectralControls.h HelpSpectral.h SpectralDistance.h SpectralTests.h

SOURCES = $(COMMAND).cpp \
	../InputHandler/ControlFeature.cpp \
	../InputHandler/InputHandler.cpp \
	../InputHandler/LatticeCell.cpp \
	../LatticeRepresentationLib/B4.cpp \
	../LatticeRepresentationLib/C3.cpp \
	../LatticeRepresentationLib/C3Plot.cpp \
	../LatticeRepresentationLib/CellInputData.cpp \
	../LatticeRepresentationLib/ColorTables.cpp \
	../LatticeRepresentationLib/DC7u.cpp \
	../LatticeRepresentationLib/D13.cpp \
	../LatticeRepresentationLib/D7_Boundary.cpp \
	../LatticeRepresentationLib/D7_BoundaryList.cpp \
	../LatticeRepresentationLib/D7_ClassifySubboundaries.cpp \
	../LatticeRepresentationLib/D7.cpp \
	../LatticeRepresentationLib/D7_Subboundary.cpp \
	../LatticeRepresentationLib/Delone.cpp \
	../LatticeRepresentationLib/DeloneFitResults.cpp \
	../LatticeRepresentationLib/EnhancedS6.cpp \
	../LRL_Tools/FileOperations.cpp \
	../LatticeRepresentationLib/G6.cpp \
	../LRL_Tools/HSV.cpp \
	../LRL_Tools/RGB.cpp \
	../LRL_Tools/GetDate.cpp \
	../LRL_Tools/LRL_CreateFileName.cpp \
	../LatticeRepresentationLib/GenerateLatticeTypeExamples.cpp \
	../LatticeRepresentationLib/LabeledSellaMatrices.cpp \
	../LatticeRepresentationLib/LatticeConverter.cpp \
	../LatticeRepresentationLib/LRL_Cell.cpp \
	../LatticeRepresentationLib/LRL_Cell_Degrees.cpp \
	../LatticeRepresentationLib/LRL_CoordinateConversionMatrices.cpp \
	../LRL_Tools/LRL_inverse.cpp \
	../LRL_Tools/LRL_MaximaTools.cpp \
	../LatticeRepresentationLib/LRL_ReadLatticeData.cpp \
	../LRL_Tools/LRL_StringTools.cpp \
	../LatticeRepresentationLib/MatD13.cpp \
	../LatticeRepresentationLib/MatD7.cpp \
	../LatticeRepresentationLib/MatG6.cpp \
	../LatticeRepresentationLib/MatMN.cpp \
	../LatticeRepresentationLib/MatN.cpp \
	../LatticeRepresentationLib/MatS6.cpp \
	../LatticeRepresentationLib/Niggli.cpp \
	../LatticeRepresentationLib/Polar.cpp \
	../LatticeRepresentationLib/S6.cpp \
	../LatticeRepresentationLib/S6Dist.cpp \
	../LatticeRepresentationLib/S6_Matrices.cpp \
	../LatticeRepresentationLib/Selling.cpp \
	../LatticeRepresentationLib/S6BoundaryTransforms.cpp \
	../LatticeRepresentationLib/VecN.cpp \
	../LatticeRepresentationLib/V7.cpp \
	../LRL_Tools/LRL_Vector3.cpp \
	../LatticeRepresentationLib/Vector_2.cpp \
	../LatticeRepresentationLib/PrintTable.cpp \
	../LatticeRepresentationLib/WebIO.cpp \
	../LatticeRepresentationLib/C3_FromB4.cpp \
	../LatticeRepresentationLib/C3_FromD7.cpp \
	../LatticeRepresentationLib/D7_FromB4.cpp \
	../LatticeRepresentationLib/D7_FromC3.cpp \
	../LatticeRepresentationLib/G6_FromB4.cpp \
	../LatticeRepresentationLib/G6_FromC3.cpp \
	../LatticeRepresentationLib/G6_FromD13.cpp \
	../LatticeRepresentationLib/G6_FromD7.cpp \
	../LatticeRepresentationLib/G6_FromDC7u.cpp \
	../LatticeRepresentationLib/LRL_Cell_FromB4.cpp \
	../LatticeRepresentationLib/LRL_Cell_FromC3.cpp \
	../LatticeRepresentationLib/LRL_Cell_FromD13.cpp \
	../LatticeRepresentationLib/LRL_Cell_FromD7.cpp \
	../LatticeRepresentationLib/LRL_Cell_FromP3.cpp \
	../LatticeRepresentationLib/P3.cpp

all:	$(COMMAND)

$(COMMAND):	$(SOURCES) $(HEADERS)
	$(CXX) $(CXXFLAGS) -I . -I ../LatticeRepresentationLib -I ../LRL_Tools -I ../InputHandler -I ../MultiMetricDists -o $(COMMAND) $(SOURCES)

clean:
	rm -rf $(COMMAND)

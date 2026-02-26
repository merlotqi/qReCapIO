// ##########################################################################
// #                                                                        #
// #                              CLOUDCOMPARE                              #
// #                                                                        #
// #  This program is free software; you can redistribute it and/or modify  #
// #  it under the terms of the GNU General Public License as published by  #
// #  the Free Software Foundation; version 2 or later of the License.      #
// #                                                                        #
// #  This program is distributed in the hope that it will be useful,       #
// #  but WITHOUT ANY WARRANTY; without even the implied warranty of        #
// #  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the          #
// #  GNU General Public License for more details.                          #
// #                                                                        #
// #          COPYRIGHT: EDF R&D / TELECOM ParisTech (ENST-TSI)             #
// #                                                                        #
// ##########################################################################

#include "RcsFilter.h"

#include <QDir>
#include <QFileInfo>
#include <ccHObjectCaster.h>
#include <ccPointCloud.h>
#include <ccScalarField.h>
#include <data/IRCPointIterator.h>
#include <data/RCPointBuffer.h>
#include <data/RCPointIteratorSettings.h>
#include <data/RCProjectImporter.h>
#include <data/RCScan.h>
#include <data/RCScanImportSession.h>
#include <foundation/RCBuffer.h>
#include <foundation/RCCode.h>
#include <foundation/RCFilesystem.h>
#include <foundation/RCQuaternion.h>
#include <foundation/RCString.h>
#include <foundation/RCTransform.h>
#include <importexport/RCImportOptions.h>
#include <qmath.h>


using namespace Autodesk::RealityComputing::Foundation;
using namespace Autodesk::RealityComputing::Data;

RcsFilter::RcsFilter()
    : FileIOFilter({"Rcs Filter", 3.0f, QStringList{"rcs"}, "rcs", QStringList{"AutoDesk ReCap Scan File (*.rcs)"}, QStringList{"AutoDesk ReCap Scan File (*.rcs)"}, Import | Export})
{
}

CC_FILE_ERROR RcsFilter::loadFile(const QString& filename, ccHObject& container, LoadParameters& parameters)
{
	RCCode errorCode;
	auto   rcScan = RCScan::loadFile(filename.toStdWString(), RCFileAccess::ReadOnly, errorCode);
	if (rcScan == nullptr)
	{
		return CC_FILE_ERROR::CC_FERR_BAD_ARGUMENT;
	}

	bool hasColor     = rcScan->hasColors();
	bool hasNormal    = rcScan->hasNormals();
	bool hasIntensity = rcScan->hasIntensities();
	bool hasTimestamp = rcScan->hasTimeStamp();

	RCPointIteratorSettings settings;
	settings.setDensity(-1.0); // highest density
	settings.setIsVisiblePointsOnly(true);

	size_t pointCount = 0;

	ccPointCloud* cloud = new ccPointCloud();
	cloud->setName(rcScan->getName().getString());
	cloud->reserve(rcScan->getNumberOfPoints());
	if (hasColor)
	{
		cloud->reserveTheRGBTable();
	}
	if (hasNormal)
	{
		cloud->reserveTheNormsTable();
	}

	ccScalarField* classificationSF = nullptr;
	ccScalarField* intensitySF      = nullptr;

	size_t currentPointIndex = 0;
	auto   pointIterator     = rcScan->createPointIterator(settings);
	bool   validPt           = pointIterator->moveToPoint(currentPointIndex);
	while (validPt)
	{
		auto&& pt = pointIterator->getPoint();

		if (currentPointIndex == 0)
		{
			if (pt.hasClassification())
			{
				classificationSF = new ccScalarField("classification");
				classificationSF->reserveSafe(rcScan->getNumberOfPoints());
				cloud->addScalarField(classificationSF);
			}
			if (pt.hasIntensity())
			{
				intensitySF = new ccScalarField("intensity");
				intensitySF->reserveSafe(rcScan->getNumberOfPoints());
				cloud->addScalarField(intensitySF);
			}
		}

		const auto& pos = pt.getPosition();
		cloud->addPoint(CCVector3(pos.x, pos.y, pos.z));

		if (hasColor)
		{
			const auto& rgba = pt.getColor();
			cloud->addColor(ccColor::Rgba(rgba.x, rgba.y, rgba.z, rgba.w));
		}

		if (hasNormal)
		{
			const auto& normal = pt.getNormal();
			cloud->addNorm(CCVector3(normal.x, normal.y, normal.z));
		}

		if (classificationSF)
		{
			const auto& cls = pt.getClassification();
			classificationSF->addElement(cls);
		}

		if (intensitySF)
		{
			const auto& intensity = pt.getIntensity();
			intensitySF->addElement(intensity);
		}

		validPt = pointIterator->moveToNextPoint();
		currentPointIndex++;
	}

	container.addChild(cloud);

	return CC_FILE_ERROR::CC_FERR_NO_ERROR;
}

bool RcsFilter::canSave(CC_CLASS_ENUM type, bool& multiple, bool& exclusive) const
{
	if (type == CC_TYPES::POINT_CLOUD)
	{
		multiple  = false;
		exclusive = true;
		return true;
	}

	return false;
}

CC_FILE_ERROR RcsFilter::saveToFile(ccHObject* entity, const QString& filepath, const SaveParameters& parameters)
{
	ccPointCloud* cloud = ccHObjectCaster::ToPointCloud(entity);
	if (!cloud)
		return CC_FILE_ERROR::CC_FERR_BAD_ENTITY_TYPE;

	auto checkGpstime = [&]() -> int
	{
		int idx = cloud->getScalarFieldIndexByName("GPS Time", true);
		if (idx > -1)
			return idx;
		return cloud->getScalarFieldIndexByName("GPS_Time", true);
	};

	bool hasColor          = cloud->hasColors();
	bool hasNormal         = cloud->hasNormals();
	int  intensityIdx      = cloud->getScalarFieldIndexByName("intensity", true);
	int  classificationIdx = cloud->getScalarFieldIndexByName("Classification", true);
	int  gpsTimeIdx        = checkGpstime();

	CoreLib::ScalarField* intensitySF{nullptr};
	CoreLib::ScalarField* classificationSF{nullptr};
	CoreLib::ScalarField* gpstimeSF{nullptr};
	if (intensityIdx > -1)
	{
		intensitySF = cloud->getScalarField(intensityIdx);
	}
	if (classificationIdx > -1)
	{
		classificationSF = cloud->getScalarField(classificationIdx);
	}
	if (gpsTimeIdx > -1)
	{
		gpstimeSF = cloud->getScalarField(gpsTimeIdx);
	}

	QFileInfo fileInfo(filepath);
	QString   filename = fileInfo.baseName();
	QString   dirPath  = fileInfo.absolutePath();
	QDir      dir;
	bool      success = dir.mkpath(dirPath);

	size_t        totalPoints = cloud->size();
	RCPointBuffer pointBuffer;
	pointBuffer.resize(totalPoints);

	pointBuffer.addAttribute(RCAttributeType::Position);

	if (cloud->hasColors())
		pointBuffer.addAttribute(RCAttributeType::Color);

	if (cloud->hasNormals())
		pointBuffer.addAttribute(RCAttributeType::Normal);

	if (intensitySF)
		pointBuffer.addAttribute(RCAttributeType::Intensity);

	if (classificationSF)
		pointBuffer.addAttribute(RCAttributeType::Classification);

	if (gpstimeSF)
		pointBuffer.addAttribute(RCAttributeType::TimeStamp);

	for (size_t i = 0; i < totalPoints; i++)
	{
		CCVector3d pos = cloud->toGlobal3d<float>(*cloud->getPoint(i));
		pointBuffer.setPositionAt(i, RCVector3d(pos.x, pos.y, pos.z));

		if (cloud->hasColors())
		{
			ccColor::Rgba rgba = cloud->getPointColor(i);
			pointBuffer.setColorAt(i, RCVector4ub(rgba.r, rgba.g, rgba.b, rgba.a));
		}

		if (cloud->hasNormals())
		{
			CCVector3 normal = cloud->getPointNormal(i);
			pointBuffer.setNormalAt(i, RCVector3d(normal.x, normal.y, normal.z));
		}

		if (intensitySF)
		{
			pointBuffer.setIntensityAt(i, intensitySF->getValue(i));
		}

		if (classificationSF)
		{
			pointBuffer.setClassificationAt(i, classificationSF->getValue(i));
		}

		if (gpstimeSF)
		{
			pointBuffer.setTimeStampAt(i, gpstimeSF->getValue(i));
		}
	}

	RCImportPointCloudSettings importSettings;
	importSettings.scanType = RCScanType::Stationary;
	importSettings.scanName = filename.toStdWString();

	auto progressCallback = [](const RCIOStatus& status)
	{
		std::wcout << L"Import Progress: " << status.getTotalProgress() << L"%" << std::endl;
	};

	RCCode errorCode = RCProjectImporter::createScanFromPoints(pointBuffer, dirPath.toStdWString(), importSettings, progressCallback);

	return CC_FILE_ERROR::CC_FERR_NO_ERROR;
}

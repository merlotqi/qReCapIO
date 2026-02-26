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

#include "RcpFilter.h"

#include <QFileInfo>
#include <ccHObjectCaster.h>
#include <ccPointCloud.h>
#include <data/IRCPointIterator.h>
#include <data/RCPointBuffer.h>
#include <data/RCPointIteratorSettings.h>
#include <data/RCProjectImportSession.h>
#include <data/RCProjectImporter.h>
#include <data/RCScan.h>
#include <foundation/RCBuffer.h>
#include <foundation/RCCode.h>
#include <foundation/RCFilesystem.h>
#include <foundation/RCQuaternion.h>
#include <foundation/RCString.h>
#include <foundation/RCTransform.h>
#include <importexport/RCImportOptions.h>


using namespace Autodesk::RealityComputing::Foundation;
using namespace Autodesk::RealityComputing::Data;

RcpFilter::RcpFilter()
    : FileIOFilter({"Rcp Filter", 3.0f, QStringList{"rcp"}, "rcp", QStringList{"AutoDesk ReCap Project (*.rcp)"}, QStringList{"AutoDesk ReCap Project (*.rcp)"}, Export})
{
}

CC_FILE_ERROR RcpFilter::loadFile(const QString& filename, ccHObject& container, LoadParameters& parameters)
{
	return CC_FILE_ERROR::CC_FERR_NOT_IMPLEMENTED;
}

bool RcpFilter::canSave(CC_CLASS_ENUM type, bool& multiple, bool& exclusive) const
{
	if (type == CC_TYPES::POINT_CLOUD)
	{
		multiple  = false;
		exclusive = true;
		return true;
	}

	return false;
}

CC_FILE_ERROR RcpFilter::saveToFile(ccHObject* entity, const QString& filename, const SaveParameters& parameters)
{
	ccPointCloud* cloud = ccHObjectCaster::ToPointCloud(entity);
	if (!cloud)
		return CC_FILE_ERROR::CC_FERR_BAD_ENTITY_TYPE;

	RCCode errorCode;
	auto   projectImportSession =
	    RCProjectImportSession::init(filename.toStdWString(), RCFileMode::New, errorCode, NULL, NULL);
	if (!projectImportSession || errorCode != RCCode::OK)
	{
		return CC_FILE_ERROR::CC_FERR_BAD_ARGUMENT;
	}

	RCScanMetadata scan1Metadata;
	scan1Metadata.name                = cloud->getName().toStdWString();
	scan1Metadata.provider            = RCScanProvider::ReCap;
	scan1Metadata.type                = RCScanType::Stationary;
	scan1Metadata.isStructured        = false;
	scan1Metadata.estimatedPointCount = cloud->size();

	RCScanImportOptions scan1Options;
	scan1Options.pointDistanceInMM  = 1;
	scan1Options.normalizeIntensity = true;
	scan1Options.updateCacheFiles   = true;

	errorCode = projectImportSession->addScan(scan1Metadata, scan1Options);
	if (errorCode != RCCode::OK)
	{
		return CC_FILE_ERROR::CC_FERR_BAD_ARGUMENT;
	}

	const size_t batchSize = 500000;

	return CC_FILE_ERROR::CC_FERR_NO_ERROR;
}

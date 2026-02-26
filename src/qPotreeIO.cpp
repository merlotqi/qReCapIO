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
#include "qReCapIO.h"


qReCapIO::qReCapIO(QObject* parent)
    : QObject(parent)
    , ccIOPluginInterface(":/CC/plugin/qReCapIO/info.json")
{
}

void qReCapIO::registerCommands(ccCommandLineInterface* cmd)
{
	Q_UNUSED(cmd);
}

ccIOPluginInterface::FilterList qReCapIO::getFilters()
{
	return {FileIOFilter::Shared(new RcpFilter)};
}

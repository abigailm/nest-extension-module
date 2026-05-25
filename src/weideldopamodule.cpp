/*
 *  weideldopamodule.cpp
 *
 *  This file is part of NEST.
 *
 *  Copyright (C) 2004 The NEST Initiative
 *
 *  NEST is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 2 of the License, or
 *  (at your option) any later version.
 *
 *  NEST is distributed in the hope that it will be useful,
 *  but WITHOUT ANY WARRANTY; without even the implied warranty of
 *  MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *  GNU General Public License for more details.
 *
 *  You should have received a copy of the GNU General Public License
 *  along with NEST.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

// include headers with your own stuff
#include "dopa_connection.h"
#include "global_volume_transmitter.h"


// Includes from NEST
#include "nest_extension_interface.h"

namespace weideldopanest
{
  class WeidelDopaModule : public nest::NESTExtensionInterface
  {
  public:
      WeidelDopaModule() {}
    virtual ~WeidelDopaModule() {}

    void initialize() override;
  };
}

// Define module instance outside of namespace to avoid name-mangling problems
weideldopanest::WeidelDopaModule weideldopamodule_LTX_module;

void weideldopanest::WeidelDopaModule::initialize()
{
    /* Register the dopaminergic synapse type.
     */
  weideldopanest::register_dopa_connection( "dopa_connection" );

    /* Register the gloabl volume transmitter.
     */
  weideldopanest::register_global_volume_transmitter( "global_volume_transmitter" );
}


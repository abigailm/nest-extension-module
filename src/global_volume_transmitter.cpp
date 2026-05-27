/*
 *  global_volume_transmitter.cpp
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

#include "global_volume_transmitter.h"

// C++ includes:
#include <numeric>
#include "dict_util.h"
#include <iostream>
#include <fstream>

// Includes from nestkernel:
#include "connector_base.h"
#include "exceptions.h"
#include "kernel_manager.h"
#include "spikecounter.h"
#include "nest_impl.h"

using namespace nest;

void
weideldopanest::register_global_volume_transmitter( const std::string& name )
{
  register_node_model< global_volume_transmitter >( name );
}

/* ----------------------------------------------------------------
 * Default constructor defining default parameters
 * ---------------------------------------------------------------- */

weideldopanest::global_volume_transmitter::Parameters_::Parameters_()
  : deliver_interval_( 1 ) // in steps of mindelay
  , tau_(20.)
  , fn_log_("")
{
}

/* ----------------------------------------------------------------
 * Parameter and state extractions and manipulation functions
 * ---------------------------------------------------------------- */

void
weideldopanest::global_volume_transmitter::Parameters_::get( Dictionary& d ) const
{
  d[ nest::names::deliver_interval ] = deliver_interval_;
  d[ "tau" ] = tau_;
  d[ "filename"] = fn_log_;
}

void weideldopanest::global_volume_transmitter::Parameters_::set( const Dictionary& d, nest::Node* node )
{
  update_value_param( d, nest::names::deliver_interval, deliver_interval_, node );
  update_value_param( d, "tau", tau_, node);
  update_value_param( d, "filename", fn_log_, node);
}

/* ----------------------------------------------------------------
 * Default and copy constructor for global_volume transmitter
 * ---------------------------------------------------------------- */

weideldopanest::global_volume_transmitter::global_volume_transmitter()
  : nest::ArchivingNode()
  , P_()
  , local_device_id_( 0 )
{
}

weideldopanest::global_volume_transmitter::global_volume_transmitter( const global_volume_transmitter& n )
  : nest::ArchivingNode( n )
  , P_( n.P_ )
  , local_device_id_( n.local_device_id_ )
{
}


void
weideldopanest::global_volume_transmitter::init_buffers_()
{
  B_.trace_ = 0;
  B_.resolution_ = nest::Time::get_resolution().get_ms();
  ArchivingNode::clear_history();
  B_.fh_.open(P_.fn_log_);
}

void
weideldopanest::global_volume_transmitter::pre_run_hook()
{
  // AM: probably nothing to do here; compare with volume_transmitter
  
}


void
weideldopanest::global_volume_transmitter::update( const nest::Time&, const long from, const long to )
{

  B_.trace_ *=  std::exp(- (to-from) * B_.resolution_ / P_.tau_);

  // trace delivered to the target synapses
  if ( ( nest::kernel().simulation_manager.get_slice_origin().get_steps() + to )
      % ( P_.deliver_interval_ * nest::kernel().connection_manager.get_min_delay() )
    == 0 )
  {

      double t_trig = nest::Time(nest::Time::step( nest::kernel().simulation_manager.get_slice_origin().get_steps() + to ) ).get_ms();

      nest::kernel().connection_manager.trigger_update_weight(
        get_node_id(), B_.trace_, t_trig );


  }

 // 1000 times min delay 
  if ( ( nest::kernel().simulation_manager.get_slice_origin().get_steps() + to ) % ( 1000 * nest::kernel().connection_manager.get_min_delay() )
    == 0 )
  {

      double t_trig = nest::Time(nest::Time::step( nest::kernel().simulation_manager.get_slice_origin().get_steps() + to ) ).get_ms();
      B_.fh_ << t_trig << "\t" << B_.trace_ << std::endl; 
  }
  
}

void
weideldopanest::global_volume_transmitter::handle( nest::SpikeEvent& e )
{
    B_.trace_ += e.get_multiplicity()/P_.tau_;
}

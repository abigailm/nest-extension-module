/*
 *  dopa_connection.cpp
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

#include "dopa_connection.h"

// Includes from nestkernel:
#include "common_synapse_properties.h"
#include "connector_model.h"
#include "event.h"
#include "kernel_manager.h"
#include "nest_impl.h"



void
weideldopanest::register_dopa_connection( const std::string& name )
{
    nest::register_connection_model< dopa_connection >( name );
}

namespace weideldopanest
{
//
// Implementation of class DopaCommonProperties.
//

DopaCommonProperties::DopaCommonProperties()
  : CommonSynapseProperties()
  , global_volume_transmitter_( nullptr )
  , A_( 0.1 )
  , tau_( 100.0 )
  , tau_n_( 20.0 )
  , b_plus_( 0.0 )
  , b_minus_( 0.0 )
  , n_threshold_( 2.0 )
  , n_tau_avg_( 10000.0 )
  , n_abs_( false )
  , Wmin_( 0.0 )
  , Wmax_( 200.0 )
  , LTD_scaling_( 1.0 )
  , tau_decay_( 0.0 )
  , weight0_( 1.0 )
  , heaviside_( true )
  , target_rate_ (8.)
  , scaling_ratio_(0.)
{
}

void
DopaCommonProperties::get_status( Dictionary& d ) const
{
  CommonSynapseProperties::get_status( d );
  d[ "A" ] = A_;
  d[ nest::names::tau ] = tau_;
  d[ "tau_n" ] = tau_n_;
  d[ "b_plus" ] = b_plus_;
  d[ "b_minus" ] = b_minus_;
  d[ "n_threshold" ] = n_threshold_;
  d[ "tau_avg" ] = n_tau_avg_;
  d[ "n_tabs" ] = n_abs_;
  d[ nest::names::Wmax ] = Wmax_;
  d[ nest::names::Wmin ] = Wmin_;
  d[ "LTP_scaling" ] = LTD_scaling_;
  d[ "tau_decay"] = tau_decay_;
  d[ "weight0"] = weight0_;
  d[ "heaviside" ] = heaviside_;
    d[ "target_rate" ] = target_rate_;
    d[ "scaling_ratio" ] = scaling_ratio_;
  d[ nest::names::volume_transmitter ] = nest::NodeCollection::create( global_volume_transmitter_ );
}

void
DopaCommonProperties::set_status( const Dictionary& d,
  nest::ConnectorModel& cm )
{
  CommonSynapseProperties::set_status( d, cm );

  nest::NodeCollectionPTR gvt_nc;
  if ( d.update_value( nest::names::volume_transmitter, gvt_nc ) )
  {
    if ( gvt_nc->size() != 1 )
    {
      throw nest::BadProperty( "Property volume_transmitter must be a single element NodeCollection" );
    }

    const size_t tid = nest::kernel().vp_manager.get_thread_id();
    nest::Node* gvt_node = nest::kernel().node_manager.get_node_or_proxy( ( *gvt_nc )[ 0 ], tid );
    global_volume_transmitter* gvt = dynamic_cast< global_volume_transmitter* >( gvt_node );
    if ( not gvt )
    {
      throw nest::BadProperty( "Property volume_transmitter must be set to a node of type volume_transmitter" );
    }

    global_volume_transmitter_ = gvt;
  }
    

  d.update_value("A", A_);
  d.update_value( nest::names::tau, tau_);
  d.update_value( nest::names::tau_n, tau_n_ );
  d.update_value( "n_threshold", n_threshold_ );
  d.update_value("tau_avg", n_tau_avg_);
  d.update_value("n_abs", n_abs_ );
  d.update_value("b_plus", b_plus_ );
  d.update_value("b_minus", b_minus_ );
  d.update_value( nest::names::Wmin, Wmin_ );
  d.update_value( nest::names::Wmax, Wmax_ );
  d.update_value("LTD_scaling", LTD_scaling_);
  d.update_value("tau_decay", tau_decay_);
  d.update_value("weight0", weight0_);
  d.update_value("heaviside", heaviside_);
  d.update_value( "target_rate", target_rate_);
  d.update_value("scaling_ratio", scaling_ratio_);
}

nest::Node*
DopaCommonProperties::get_node()
{
  if ( not global_volume_transmitter_ )
    throw nest::BadProperty(
      "No volume transmitter has been assigned to the synapse." );
  else
  {
    return global_volume_transmitter_;
  }

}




} // of namespace weideldopanest

/*
*  dopa_connection.h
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

#ifndef DOPA_CONNECTION_H
#define DOPA_CONNECTION_H

// Includes from libnestutil:
#include "numerics.h"

// Includes from WeidelDopaModule:
#include "global_volume_transmitter.h"

// Includes from nestkernel:
#include "connection.h"
#include "spikecounter.h"

#include <iostream> 
#include <cmath>

namespace weideldopanest
{
void register_dopa_connection( const std::string& name );
/* BeginDocumentation

  Name: dopa_connection - Synapse type for dopamine-modulated
                                spike-timing dependent plasticity.

  Description:
 From the Repo of Philipp Weidel's paper doi: 10.3389/fncom.2021.543872
 Ported by Abigail Morrison from NEST 2.16 to NEST 3.9 in May 2026

  SeeAlso: global_volume_transmitter
*/



/**
* Class containing the common properties for all synapses of type dopamine
* connection.
*/

class DopaCommonProperties : public nest::CommonSynapseProperties
{
public:
 /**
  * Default constructor.
  * Sets all property values to defaults.
  */
 DopaCommonProperties();

 /**
  * Get all properties and put them into a dictionary.
  */
 void get_status( Dictionary& d ) const;

 /**
  * Set properties from the values given in dictionary.
  */
 void set_status( const Dictionary& d, nest::ConnectorModel& cm );

 nest::Node* get_node();

 long get_vt_node_id() const;

 global_volume_transmitter* global_volume_transmitter_;
 double A_;
 double tau_;
 double tau_n_;
 double b_plus_;
 double b_minus_;
 double n_threshold_;
 double n_tau_avg_;
 bool n_abs_;
 double Wmin_;
 double Wmax_;
 double LTD_scaling_;
 double tau_decay_;
 double weight0_;
 bool heaviside_;
 double target_rate_;
 double scaling_ratio_;
};

inline long
DopaCommonProperties::get_vt_node_id() const
{
    if ( global_volume_transmitter_ )
    {
      return global_volume_transmitter_->get_node_id();
    }
    else
    {
      return -1;
    }
}

/**
* Class representing a DopaConnection with homogeneous parameters,
* i.e. parameters are the same for all synapses.
*/


template < typename targetidentifierT >
class dopa_connection : public nest::Connection< targetidentifierT >
{

public:

 typedef DopaCommonProperties CommonPropertiesType;
 typedef nest::Connection< targetidentifierT > ConnectionBase;
    
static constexpr nest::ConnectionModelProperties properties = nest::ConnectionModelProperties::HAS_DELAY
    | nest::ConnectionModelProperties::IS_PRIMARY | nest::ConnectionModelProperties::SUPPORTS_HPC
    | nest::ConnectionModelProperties::SUPPORTS_LBL;

 /**
  * Default Constructor.
  * Sets default values for all parameters. Needed by GenericConnectorModel.
  */
 dopa_connection();

 /**
  * Copy constructor from a property object.
  * Needs to be defined properly in order for GenericConnector to work.
  */
 dopa_connection( const dopa_connection& ) = default;
 dopa_connection& operator=( const dopa_connection& ) = default;

 // Explicitly declare all methods inherited from the dependent base
 // ConnectionBase. This avoids explicit name prefixes in all places these
 // functions are used. Since ConnectionBase depends on the template parameter,
 // they are not automatically found in the base class.
 using ConnectionBase::get_delay;
 using ConnectionBase::get_delay_steps;
 using ConnectionBase::get_rport;
 using ConnectionBase::get_target;

 /**
  * Get all properties of this connection and put them into a dictionary.
  */
 void get_status( Dictionary& d ) const;

 /**
  * Set properties of this connection from the values given in dictionary.
  */
 void set_status( const Dictionary& d, nest::ConnectorModel& cm );
    
 /**
 * Checks to see if illegal parameters are given in syn_spec.
 *
 * The illegal parameters are: vt, A_minus, A_plus, Wmax, Wmin, b, tau_c,
 * tau_n, tau_plus, c and n. The last two are prohibited only if we have more
 * than one thread.
 * (copied blindly by AM from stdp_dopamine_synapse)
 */
 void check_synapse_params( const Dictionary& d ) const;
    
 /**
  * Send an event to the receiver of this connection.
  * \param e The event to send
  */
 bool send( nest::Event& e, size_t t, const DopaCommonProperties& cp );

 void trigger_update_weight( size_t t,
   const double trace,
   double t_trig,
   const DopaCommonProperties& cp );

 void trigger_update_weight( size_t t,
   const std::vector< nest::spikecounter >& dopa_spikes,
   double t_trig,
   const DopaCommonProperties& cp ) {};

 class ConnTestDummyNode : public nest::ConnTestDummyNodeBase
 {
 public:
   // Ensure proper overriding of overloaded virtual functions.
   // Return values from functions are ignored.
   using nest::ConnTestDummyNodeBase::handles_test_event;
   size_t
   handles_test_event( nest::SpikeEvent&, size_t ) override
   {
     return nest::invalid_port;
   }
 };

 /*
  * This function calls check_connection on the sender and checks if the
  * receiver accepts the event type and receptor type requested by the sender.
  * Node::check_connection() will either confirm the receiver port by returning
  * true or false if the connection should be ignored.
  * We have to override the base class' implementation, since for STDP
  * connections we have to call register_stdp_pl_connection on the target
  * neuron to inform the Archiver to collect spikes for this connection.
  * Further, the STDP dopamine synapse requires a volume transmitter to be set
  * before any simulation is performed. Checking this satisfies ticket #926.
  *
  * \param s The source node
  * \param r The target node
  * \param receptor_type The ID of the requested receptor type
  * \param t_lastspike last spike produced by presynaptic neuron (in ms)
  */
 void
 check_connection( nest::Node& s, nest::Node& t, size_t receptor_type, const CommonPropertiesType& cp )
 {
   if ( not cp.global_volume_transmitter_ )
     throw nest::BadProperty(
       "No global volume transmitter has been assigned to the dopamine synapse." );

   ConnTestDummyNode dummy_target;
   ConnectionBase::check_connection_( dummy_target, s, t, receptor_type );

   t.register_stdp_connection( t_last_spike_ - get_delay(), get_delay() );
 }

 void
 set_weight( double w )
 {
   weight_ = w;
 }

private:
 void process_next_(size_t t, double t0, double t1, const DopaCommonProperties& cp );


 // data members of each connection
 double weight_;
 double Kplus_;
 double Kminus_;
 double n_;
 double running_avg_;


 // time of last update, which is either time of last presyn. spike or
 // time-driven update
 double t_last_update_;
 double t_last_spike_;
 int dopa_spikes_idx_;
};

template < typename targetidentifierT >
constexpr nest::ConnectionModelProperties dopa_connection< targetidentifierT >::properties;


//
// Implementation of class dopa_connection.
//

template < typename targetidentifierT >
dopa_connection< targetidentifierT >::dopa_connection()
 : ConnectionBase()
 , weight_( 1.0 )
 , Kplus_( 0.0 )
 , n_( 0.0 )
 , running_avg_( 0.0 )
 , dopa_spikes_idx_( 0 )
 , t_last_update_( 0.0 )
 , t_last_spike_( 0.0 )
{
}

template < typename targetidentifierT >
void
dopa_connection< targetidentifierT >::get_status( Dictionary& d ) const
{

 // base class properties, different for individual synapse
 ConnectionBase::get_status( d );
 d[ nest::names::weight ] = weight_;

 // own properties, different for individual synapse
 d[ nest::names::Kplus ] = Kplus_;
 //d[ nest::names::Kminus ] = Kminus_;
//why wasn't this visible in the nest::names namespace?
 d[ "Kminus" ] = Kminus_;
 d[ nest::names::n ] = n_;
 d[ "running_avg" ] = running_avg_;
}
 
template < typename targetidentifierT >
void
dopa_connection< targetidentifierT >::set_status( const Dictionary& d,
                                                 nest::ConnectorModel& cm )
{
 // base class properties
 ConnectionBase::set_status( d, cm );
 d.update_value( nest::names::weight, weight_ );

 d.update_value( nest::names::n, n_ );

 d.update_value( nest::names::Kplus, Kplus_ );
 if ( Kplus_ < 0 )
    {
      throw nest::BadProperty( "Kplus must be non-negative." );
    }

 //why isn't Kminus visible in nest::names?
 d.update_value( "Kminus", Kminus_ );
 if ( Kminus_ < 0 )
    {
      throw nest::BadProperty( "Kminus must be non-negative." );
    }
 d.update_value( "running_avg", running_avg_ );
}

/*
 * This function copied blindly by AM from stdp_dopamine_synapse
 */
template < typename targetidentifierT >
void
dopa_connection< targetidentifierT >::check_synapse_params( const Dictionary& syn_spec ) const
{
  // Setting of parameter n not thread safe.
  if ( nest::kernel().vp_manager.get_num_threads() > 1 )
  {
    if ( syn_spec.known( nest::names::n ) )
    {
      throw nest::NotImplemented(
        "For multi-threading Connect doesn't support the setting "
        "of parameter n in stdp_dopamine_synapse. "
        "Use SetDefaults() or CopyModel()." );
    }
  }
}
/**
* Send an event to the receiver of this connection.
* \param e The event to send
* \param p The port under which this connection is stored in the Connector.
* \param t_lastspike Time point of last spike emitted
*/
template < typename targetidentifierT >
inline bool
dopa_connection< targetidentifierT >::send( nest::Event& e, size_t t, const DopaCommonProperties& cp )
{

 nest::Node* target = get_target( t );

 double t_spike = e.get_stamp().get_ms();


 //process_next_(t, t_last_update_, t_spike, cp);
 
 Kplus_ = Kplus_ * std::exp( ( t_last_spike_ - t_spike ) / cp.tau_ ) + 1.;

 t_last_spike_ = t_spike;

 e.set_receiver( *target );
 e.set_weight( weight_ );
 e.set_delay_steps( get_delay_steps() );
 e.set_rport( get_rport() );
 //e.set_Kplus( Kplus_ );
 //e.set_Kminus( Kminus_ );
 //e.set_dopa( n_ );
 e();
 return true;
}

template < typename targetidentifierT >
inline void
dopa_connection< targetidentifierT >::trigger_update_weight( size_t t,
 const double trace,
 const double t_trig,
 const DopaCommonProperties& cp )
{

    nest::Node* target = get_target( t );

    //update all traces
    n_ = trace;
    Kplus_ = Kplus_ * std::exp( ( t_last_spike_ - t_trig ) / cp.tau_ );
    Kminus_ = target->get_K_value( t_trig );

    double dt = t_trig - t_last_update_;

    double n_diff = 0;
    
    if (cp.n_tau_avg_ != 0.){
        // update running n avg
        running_avg_ -= dt * running_avg_ / cp.n_tau_avg_;
        running_avg_ += dt * n_ / cp.n_tau_avg_;
        n_diff = trace - running_avg_;
    }
    else{
        n_diff = trace - cp.n_threshold_;
    }

    if (cp.n_abs_)
        n_diff = abs(n_diff);

    double dw = 0;
    
    if (cp.heaviside_)
    {
        if (Kminus_ > cp.b_minus_ and Kplus_ > cp.b_plus_ ){
            dw = dt * cp.A_ * (Kplus_ * n_diff * Kminus_ + cp.scaling_ratio_ * (cp.target_rate_ - Kminus_) * weight_ * weight_);
        }
    }
    else
    {
        dw = dt * cp.A_ * ((Kplus_ - cp.b_plus_) * n_diff * (Kminus_ - cp.b_minus_) + cp.scaling_ratio_ * (cp.target_rate_ - Kminus_) * weight_ * weight_);
    }


    if (dw > 0){
        weight_ += dw;
    }
    else{
        weight_ += dw * cp.LTD_scaling_;
    }




    if ( weight_ > cp.Wmax_ ){
      weight_ = cp.Wmax_;
    }
    if ( weight_ < cp.Wmin_){
      weight_ = cp.Wmin_;
    }


//    if (dw > 0)
//    std::cout << "update weight at " << t_trig << " t last " << t_last_update_ << " kp " << Kplus << " km " << Kminus_ << " n " << trace << " ltd " << cp.LTD_scaling_ << " dw " << dw <<  " w " << weight_ << std::endl; 


    t_last_update_ = t_trig;
    t_last_spike_ = t_trig;
}





} // of namespace nest

#endif // of #ifndef DOPA_CONNECTION_H

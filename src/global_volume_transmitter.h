/*
*  global_volume_transmitter.h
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

#ifndef GLOBAL_VOLUME_TRANSMITTER_H
#define GLOBAL_VOLUME_TRANSMITTER_H

// Includes from nestkernel:
#include "archiving_node.h"
#include "event.h"
#include "nest_types.h"
#include "ring_buffer.h"
#include "spikecounter.h"

// c++ includes
#include <iostream>
#include <fstream>


namespace weideldopanest
{
   void register_global_volume_transmitter( const std::string& name );

/* BeginDocumentation

Name: global_volume_transmitter - Node used in combination with neuromodulated synaptic
plasticity. It collects all spikes emitted by the population of neurons
connected to the global_volume transmitter and transmits the signal to a user-specific
subset of synapses.

Description:
From the Repo of Philipp Weidel's paper doi: 10.3389/fncom.2021.543872
Ported by Abigail Morrison from NEST 2.16 to NEST 3.9 in May 2026

SeeAlso: dopa_connection

*/


/**
* global_volume transmitter class.
*
* This class manages spike recording for normal and precise spikes. It
* receives spikes via its handle(SpikeEvent&) method and buffers them. In the
* update() method it stores the newly collected buffer elements, which are
* delivered in time steps of (d_min*deliver_interval) to the neuromodulated
* synapses. In addition the synapses can ask the global_volume transmitter to deliver
* the elements stored in the update() method with the method deliver_spikes().
*
* @ingroup Devices
*/
//class ConnectorBase;



class global_volume_transmitter : public nest::ArchivingNode
{

public:
  /**
   * The constructor is only used to create the model prototype in the model
   * manager.
   */
 global_volume_transmitter();
 global_volume_transmitter( const global_volume_transmitter& );
    
    /**
     * Import sets of overloaded virtual functions.
     * @see Technical Issues / Virtual Functions: Overriding, Overloading, and
     * Hiding
     */
    using nest::Node::handle;
    using nest::Node::handles_test_event;
 

 void handle( nest::SpikeEvent& ) override;

 size_t handles_test_event( nest::SpikeEvent&, size_t ) override;

 void get_status( Dictionary& d ) const override;
 void set_status( const Dictionary& d ) override;

  /**
   * Since volume transmitters are duplicated on each thread, and are
   * hence treated just as devices during node creation, we need to
   * define the corresponding setter and getter for local_device_id.
   **/
  void set_local_device_id( const size_t ldid ) override;
  size_t get_local_device_id() const override;
  const std::vector< nest::spikecounter >& deliver_spikes();
    
  bool
  has_proxies() const override
  {
    return false;
  }
       
  bool
  local_receiver() const override
  {
    return false;
   }
       
  std::string
  get_element_type() const override
  {
    return nest::names::other;
  }

  

private:
 //! Reset internal buffers
 void init_buffers_() override;
    
 //! Initialize auxiliary quantities, leave parameters and state untouched.
 void pre_run_hook() override;

 //! Take device through given time interval
 void update( const nest::Time&, const long, const long ) override;

 // --------------------------------------------

 /**
  * Independent parameters of the model.
  */
 struct Parameters_
 {
   Parameters_();
   void get( Dictionary& ) const;
   void set( const Dictionary&, nest::Node* node);
   long deliver_interval_; //!< update interval in d_min time steps
   double tau_;
   std::string fn_log_;
 };

 //-----------------------------------------------

 struct Buffers_
 {
     double trace_;
     double resolution_;
     std::ofstream fh_;
 };

 Parameters_ P_;
 Buffers_ B_;

 size_t local_device_id_;
};

inline size_t
weideldopanest::global_volume_transmitter::handles_test_event( nest::SpikeEvent&, size_t receptor_type )
{
 if ( receptor_type != 0 )
 {
   throw nest::UnknownReceptorType( receptor_type, get_name() );
 }
 return 0;
}

inline void
weideldopanest::global_volume_transmitter::get_status( Dictionary& d ) const
{
    P_.get( d );
}

inline void
weideldopanest::global_volume_transmitter::set_status( const Dictionary& d )
{
 Parameters_ ptmp = P_; // temporary copy in case of errors
 ptmp.set( d, this );         // throws if BadProperty

 // if we get here, temporaries contain consistent set of properties
 P_ = ptmp;
}

inline void
weideldopanest::global_volume_transmitter::set_local_device_id( const size_t ldid )
{
  local_device_id_ = ldid;
}

inline size_t
weideldopanest::global_volume_transmitter::get_local_device_id() const
{
  return local_device_id_;
}

} // namespace

#endif /* #ifndef GLOBAL_VOLUME_TRANSMITTER_H */

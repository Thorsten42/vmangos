/*
 * Copyright (C) 2005-2011 MaNGOS <http://getmangos.com/>
 * Copyright (C) 2009-2011 MaNGOSZero <https://github.com/mangos/zero>
 * Copyright (C) 2011-2016 Nostalrius <https://nostalrius.org>
 * Copyright (C) 2016-2017 Elysium Project <https://github.com/elysium-project>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 */

#ifndef MANGOS_SINGLETONIMPL_H
#define MANGOS_SINGLETONIMPL_H

#include "Singleton.h"

// A dynamic module (MCM_MODULE_DLL) does not instantiate the core's singletons: Instance() of a core class is the one exported by the
// host exe, and its si_instance / si_destroyed stay there. Core and static builds are unchanged.
#ifndef MCM_MODULE_DLL

// avoid the using namespace here cuz
// its a .h file afterall

template
<
typename T,
class ThreadingModel,
class CreatePolicy,
class LifeTimePolicy
>
T& MaNGOS::Singleton<T, ThreadingModel, CreatePolicy, LifeTimePolicy>::Instance()
{
    if (!si_instance)
    {
        // double-checked Locking pattern
        Guard();

        if (!si_instance)
        {
            if (si_destroyed)
            {
                si_destroyed = false;
                LifeTimePolicy::OnDeadReference();
            }

            si_instance = CreatePolicy::Create();
            LifeTimePolicy::ScheduleCall(&DestroySingleton);
        }
    }

    return *si_instance;
}

template
<
typename T,
class ThreadingModel,
class CreatePolicy,
class LifeTimePolicy
>
void MaNGOS::Singleton<T, ThreadingModel, CreatePolicy, LifeTimePolicy>::DestroySingleton()
{
    CreatePolicy::Destroy(si_instance);
    si_instance = nullptr;
    si_destroyed = true;
}

#else

// A singleton that belongs to the module itself (the core has no Instance() for it): the module DLL
// defines it, for exactly that type, as an explicit specialization, so the DLL owns its own instance
// and no other translation unit of the module can grow a copy of a core singleton from it.
#define INSTANTIATE_MODULE_SINGLETON_1(TYPE) \
    template <> TYPE* MaNGOS::Singleton<TYPE, MaNGOS::SingleThreaded<TYPE>, MaNGOS::OperatorNew<TYPE>, MaNGOS::ObjectLifeTime<TYPE> >::si_instance = 0; \
    template <> bool MaNGOS::Singleton<TYPE, MaNGOS::SingleThreaded<TYPE>, MaNGOS::OperatorNew<TYPE>, MaNGOS::ObjectLifeTime<TYPE> >::si_destroyed = false; \
    template <> void MaNGOS::Singleton<TYPE, MaNGOS::SingleThreaded<TYPE>, MaNGOS::OperatorNew<TYPE>, MaNGOS::ObjectLifeTime<TYPE> >::DestroySingleton() \
    { \
        MaNGOS::OperatorNew<TYPE>::Destroy(si_instance); \
        si_instance = nullptr; \
        si_destroyed = true; \
    } \
    template <> TYPE& MaNGOS::Singleton<TYPE, MaNGOS::SingleThreaded<TYPE>, MaNGOS::OperatorNew<TYPE>, MaNGOS::ObjectLifeTime<TYPE> >::Instance() \
    { \
        if (!si_instance) \
        { \
            if (si_destroyed) \
            { \
                si_destroyed = false; \
                MaNGOS::ObjectLifeTime<TYPE>::OnDeadReference(); \
            } \
            si_instance = MaNGOS::OperatorNew<TYPE>::Create(); \
            MaNGOS::ObjectLifeTime<TYPE>::ScheduleCall(&DestroySingleton); \
        } \
        return *si_instance; \
    }

#endif // MCM_MODULE_DLL

#define INSTANTIATE_SINGLETON_4(TYPE, THREADINGMODEL, CREATIONPOLICY, OBJECTLIFETIME) \
    template <> TYPE* MaNGOS::Singleton<TYPE, THREADINGMODEL, CREATIONPOLICY, OBJECTLIFETIME >::si_instance = 0; \
    template <> bool MaNGOS::Singleton<TYPE, THREADINGMODEL, CREATIONPOLICY, OBJECTLIFETIME >::si_destroyed = false; \
    template class MaNGOS::Singleton<TYPE, THREADINGMODEL, CREATIONPOLICY, OBJECTLIFETIME >;

#define INSTANTIATE_SINGLETON_3(TYPE, THREADINGMODEL, CREATIONPOLICY) \
    INSTANTIATE_SINGLETON_4(TYPE, THREADINGMODEL, CREATIONPOLICY, MaNGOS::ObjectLifeTime<TYPE>)
#define INSTANTIATE_SINGLETON_2(TYPE, THREADINGMODEL) \
    INSTANTIATE_SINGLETON_3(TYPE, THREADINGMODEL, MaNGOS::OperatorNew<TYPE>)
#ifdef MCM_MODULE_DLL
// In a module DLL the only singletons a source file defines are the module's own.
#define INSTANTIATE_SINGLETON_1(TYPE) INSTANTIATE_MODULE_SINGLETON_1(TYPE)
#else
#define INSTANTIATE_SINGLETON_1(TYPE) \
    INSTANTIATE_SINGLETON_2(TYPE, MaNGOS::SingleThreaded<TYPE>)
#endif


#endif

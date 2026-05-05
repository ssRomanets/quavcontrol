#include "StateMachine.h"

StateMachine::StateMachine(void)
{

}

void StateMachine::start(void)
{
    m_active = true;
    advance();
}

void StateMachine::advance()
{
    if (m_active) {
        m_stateIndex++;
        if (m_stateIndex < stateCount()) {
            (*rgStates()[m_stateIndex])(this);
        } else {
            m_active = false;
            statesCompleted();
        }
    }
}

void StateMachine::statesCompleted(void) const
{

}

// game.h -- the state of the game as a whole
#ifndef GAME_H
#define GAME_H

#include "types.h"
#include "BaseWorld.h"

inline BaseWorld &Game::get_world()
{
    return m_world;
}

inline char *Game::get_level_dir()
{
    return m_level_dir;
}

inline char *Game::get_level_name()
{
    return m_level_name;
}

inline char *Game::get_level_dir_no_ext()
{
    return m_level_name_no_ext;
}

inline game_state_e Game::get_state() const
{
    return m_state;
}

inline lbool Game::is_running()
{
    return m_is_running;
}

inline void Game::set_game_running(int running)
{
    m_is_running = running;
}

// NULL when the level has none
inline BaseObjective *Game::objective()
{
    return (BaseObjective *) object_mgr.get_object_ptr(m_objective);
}

inline void Game::set_state(game_state_e state)
{
    m_state = state;
}

inline level_e Game::get_level_number()
{
    return m_current_level;
}

inline LevelData *Game::get_level_p()
{
    return m_current_level_p;
}

inline void Game::set_level_p(LevelData *new_lev_p)
{
    m_current_level_p = new_lev_p;
}

inline int Game::get_unique_id()
{
    m_unique_id++;
    return m_unique_id;
}

#endif

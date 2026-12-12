#pragma once

namespace sw::features
{
	class BattleMap
	{
	public:
		BattleMap(int width, int height) :
				_width(width),
				_height(height)
		{}

		bool IsInside(int x, int y) const
		{
			return x >= 0 && y >= 0 && x < _width && y < _height;
		}

	private:
		int _width;
		int _height;
	};
}
